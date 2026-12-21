#include "fifo.hpp"
#include <curl/curl.h>
#include <csignal>
#include <sstream>

std::size_t collect(char* data, std::size_t size, std::size_t count, void* context) {
    auto& body = *static_cast<std::string*>(context);
    auto n = size * count;
    if (n > 65536 - body.size()) return 0;
    try { body.append(data, n); }
    catch (...) { return 0; }
    return n;
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: quote-collector URL CA_FILE FIFO\n";
        return 1;
    }
    std::signal(SIGPIPE, SIG_IGN);
    FifoSink sink{argv[3]};
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) return 1;
    auto* curl = curl_easy_init();
    if (!curl) return 1;
    std::string body;
    if (curl_easy_setopt(curl, CURLOPT_URL, argv[1]) ||
        curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https") ||
        curl_easy_setopt(curl, CURLOPT_CAINFO, argv[2]) ||
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L) ||
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, collect) ||
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body)) {
        std::cerr << "cannot configure HTTPS request\n";
        return 1;
    }
    for (;;) {
        // A failed request may still have delivered a partial body.
        body.clear();
        auto rc = curl_easy_perform(curl);
        long status = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
        if (rc != CURLE_OK) std::cerr << curl_easy_strerror(rc) << '\n';
        else if (status != 200) std::cerr << "HTTP " << status << '\n';
        else if (!body.ends_with('\n')) std::cerr << "missing final LF\n";
        else {
            std::istringstream records(body);
            for (std::string line; std::getline(records, line); ) sink.write_line(line);
        }
        ::sleep(5);
    }
}
