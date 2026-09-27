#include "BinanceWebSocketClient.h"
#include "EventLogger.h"
#include "OrderBook.h"
#include "json.hpp"

#include <boost/asio/connect.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/ssl/host_name_verification.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <curl/curl.h>
#include <openssl/err.h>
#include <openssl/x509.h>
#include <openssl/x509_vfy.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#endif

#include <iostream>
#include <stdexcept>
#include <string>

namespace beast = boost::beast;
namespace websocket = beast::websocket;
namespace net = boost::asio;
namespace ssl = boost::asio::ssl;
using tcp = net::ip::tcp;
using json = nlohmann::json;

namespace {
constexpr char kHost[] = "stream.binance.com";
constexpr char kPort[] = "9443";
constexpr char kTarget[] = "/ws/btcusdt@depth@100ms";
constexpr char kSnapshotUrl[] = "https://api.binance.com/api/v3/depth?symbol=BTCUSDT&limit=1000";

#ifdef _WIN32
void loadWindowsRootCertificates(ssl::context& ctx) {
    HCERTSTORE certStore = CertOpenSystemStoreA(static_cast<HCRYPTPROV_LEGACY>(0), "ROOT");
    if (!certStore) {
        throw std::runtime_error("Could not open the Windows ROOT certificate store");
    }

    X509_STORE* opensslStore = SSL_CTX_get_cert_store(ctx.native_handle());
    if (!opensslStore) {
        CertCloseStore(certStore, 0);
        throw std::runtime_error("Could not access the OpenSSL certificate store");
    }

    PCCERT_CONTEXT certContext = nullptr;
    int imported = 0;

    while ((certContext = CertEnumCertificatesInStore(certStore, certContext)) != nullptr) {
        const unsigned char* encoded = certContext->pbCertEncoded;
        X509* cert = d2i_X509(nullptr, &encoded, static_cast<long>(certContext->cbCertEncoded));
        if (!cert) {
            ERR_clear_error();
            continue;
        }

        if (X509_STORE_add_cert(opensslStore, cert) == 1) {
            ++imported;
        } else {
            // Duplicate certificates are harmless. Clear the OpenSSL error queue
            // so an ignored duplicate cannot contaminate a later TLS operation.
            ERR_clear_error();
        }

        X509_free(cert);
    }

    CertCloseStore(certStore, 0);

    if (imported == 0) {
        throw std::runtime_error("No trusted root certificates could be imported from Windows");
    }
}
#endif

size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    auto* output = static_cast<std::string*>(userp);
    output->append(static_cast<char*>(contents), size * nmemb);
    return size * nmemb;
}

json fetchSnapshot() {
    CURL* curl = curl_easy_init();
    if (!curl) {
        throw std::runtime_error("Could not initialise libcurl");
    }

    std::string body;
    curl_easy_setopt(curl, CURLOPT_URL, kSnapshotUrl);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
#ifdef _WIN32
    // Tell libcurl/OpenSSL to use the native Windows CA store as well.
    curl_easy_setopt(curl, CURLOPT_SSL_OPTIONS, CURLSSLOPT_NATIVE_CA);
#endif
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    const CURLcode result = curl_easy_perform(curl);
    long httpStatus = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpStatus);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        throw std::runtime_error(std::string("Snapshot request failed: ") + curl_easy_strerror(result));
    }
    if (httpStatus != 200) {
        throw std::runtime_error("Snapshot request returned HTTP " + std::to_string(httpStatus));
    }

    json snapshot = json::parse(body);
    if (!snapshot.contains("lastUpdateId") || !snapshot.contains("bids") || !snapshot.contains("asks")) {
        throw std::runtime_error("Snapshot response did not contain the expected fields");
    }
    return snapshot;
}

bool isDepthUpdate(const json& event) {
    return event.value("e", std::string{}) == "depthUpdate" &&
           event.contains("U") && event.contains("u") &&
           event.contains("b") && event.contains("a");
}

void applyDepthUpdate(OrderBook& book, const json& event) {
    book.processUpdate(event);
}
}

void BinanceWebSocketClient::connect() {
    try {
        curl_global_init(CURL_GLOBAL_DEFAULT);

        net::io_context ioc;
        ssl::context ctx(ssl::context::tls_client);
        ctx.set_default_verify_paths();
#ifdef _WIN32
        // vcpkg OpenSSL does not automatically trust the Windows root store.
        // Import it explicitly so TLS verification works without disabling security.
        loadWindowsRootCertificates(ctx);
#endif
        ctx.set_verify_mode(ssl::verify_peer);

        tcp::resolver resolver(ioc);
        const auto endpoints = resolver.resolve(kHost, kPort);
        websocket::stream<ssl::stream<tcp::socket>> ws(ioc, ctx);
        ws.next_layer().set_verify_callback(ssl::host_name_verification(kHost));

        if (!SSL_set_tlsext_host_name(ws.next_layer().native_handle(), kHost)) {
            beast::error_code ec{static_cast<int>(::ERR_get_error()), net::error::get_ssl_category()};
            throw beast::system_error{ec};
        }

        net::connect(ws.next_layer().next_layer(), endpoints.begin(), endpoints.end());
        ws.next_layer().handshake(ssl::stream_base::client);
        ws.handshake(kHost, kTarget);

        OrderBook book;
        EventLogger logger("book_events.csv");
        beast::flat_buffer buffer;

        // Binance's local-book procedure starts the depth stream before the REST
        // snapshot. While the synchronous snapshot request runs, incoming depth
        // events remain queued by the socket. We then discard events already
        // covered by the snapshot and require the first useful event to bridge
        // snapshot lastUpdateId + 1.
        json snapshot = fetchSnapshot();
        book.replaceSnapshot(snapshot);
        unsigned long long lastUpdateId = snapshot.at("lastUpdateId").get<unsigned long long>();
        bool waitingForBridgeEvent = true;

        while (true) {
            beast::error_code ec;
            ws.read(buffer, ec);

            if (ec == websocket::error::closed) break;
            if (ec) {
                throw beast::system_error{ec};
            }

            const std::string message = beast::buffers_to_string(buffer.data());
            buffer.consume(buffer.size());

            json event;
            try {
                event = json::parse(message);
            } catch (const json::parse_error& ex) {
                std::cerr << "Ignoring invalid JSON message: " << ex.what() << '\n';
                continue;
            }

            if (!isDepthUpdate(event)) continue;

            const auto firstId = event.at("U").get<unsigned long long>();
            const auto finalId = event.at("u").get<unsigned long long>();

            // Event is entirely represented by the current snapshot/book.
            if (finalId <= lastUpdateId) {
                continue;
            }

            if (waitingForBridgeEvent) {
                const auto expected = lastUpdateId + 1;
                if (!(firstId <= expected && expected <= finalId)) {
                    if (firstId > expected) {
                        std::cerr << "Depth stream skipped the snapshot boundary; resynchronising.\n";
                        snapshot = fetchSnapshot();
                        book.replaceSnapshot(snapshot);
                        lastUpdateId = snapshot.at("lastUpdateId").get<unsigned long long>();
                    }
                    continue;
                }
                waitingForBridgeEvent = false;
            } else if (firstId > lastUpdateId + 1) {
                std::cerr << "Detected a depth-update gap; resynchronising.\n";
                snapshot = fetchSnapshot();
                book.replaceSnapshot(snapshot);
                lastUpdateId = snapshot.at("lastUpdateId").get<unsigned long long>();
                waitingForBridgeEvent = true;
                continue;
            }

            applyDepthUpdate(book, event);
            lastUpdateId = finalId;
            logger.log(event);
            book.printTopLevels();
        }

        beast::error_code closeEc;
        ws.close(websocket::close_code::normal, closeEc);
        curl_global_cleanup();
    } catch (const std::exception& ex) {
        curl_global_cleanup();
        std::cerr << "BookLite live-mode error: " << ex.what() << std::endl;
    }
}
