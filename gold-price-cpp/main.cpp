#include <array>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string runCommand(const std::string &cmd) {
    std::array<char, 4096> buffer{};
    std::string result;

    FILE *pipe = popen(cmd.c_str(), "r");
    if (!pipe) throw std::runtime_error("无法启动 curl 命令 / Failed to start curl command");

    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        result += buffer.data();
    }

    const int rc = pclose(pipe);
    if (rc != 0 || result.empty()) {
        throw std::runtime_error("网络请求失败 / Request failed");
    }

    return result;
}

std::vector<std::string> splitCSV(const std::string &line) {
    std::vector<std::string> out;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) out.push_back(item);
    return out;
}

struct Quote {
    std::string symbol;
    std::string date;
    std::string time;
    double close{};
};

Quote fetchQuoteFromStooq(const std::string &symbol) {
    const std::string url = "https://stooq.com/q/l/?s=" + symbol + "&i=d";
    const std::string cmd = "curl -fsSL --max-time 15 '" + url + "'";
    const std::string body = runCommand(cmd);

    auto fields = splitCSV(body);
    if (fields.size() < 6) {
        throw std::runtime_error("CSV 格式异常 / Unexpected CSV format");
    }

    Quote q;
    q.symbol = fields[0];
    q.date = fields[1];
    q.time = fields[2];
    try {
        q.close = std::stod(fields[5]);
    } catch (...) {
        throw std::runtime_error("解析收盘价失败 / Failed to parse close price");
    }
    return q;
}

std::string nowLocal() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
    localtime_r(&t, &tm);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

void usage(const char *prog) {
    std::cout << "用法 / Usage:\n"
              << "  " << prog << " [--usd|--cny]\n\n"
              << "说明:\n"
              << "  --usd  仅输出 XAU/USD\n"
              << "  --cny  输出 XAU/CNY (由 XAUUSD * USDCNY 计算)\n"
              << "  无参数 输出两者\n";
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        bool onlyUSD = false, onlyCNY = false;
        if (argc > 2) {
            usage(argv[0]);
            return 1;
        }
        if (argc == 2) {
            std::string a = argv[1];
            if (a == "--usd") onlyUSD = true;
            else if (a == "--cny") onlyCNY = true;
            else if (a == "-h" || a == "--help") {
                usage(argv[0]);
                return 0;
            } else {
                usage(argv[0]);
                return 1;
            }
        }

        auto gold = fetchQuoteFromStooq("xauusd");
        std::optional<Quote> fx;
        if (!onlyUSD) fx = fetchQuoteFromStooq("usdcny");

        std::cout << "========================================\n";
        std::cout << " 今日金价查询 / Gold Price Today\n";
        std::cout << " 本地时间 / Local Time: " << nowLocal() << "\n";
        std::cout << " 数据源 / Source: stooq.com\n";
        std::cout << " 报价日期 / Quote Date: " << gold.date << " " << gold.time << "\n";
        std::cout << "========================================\n";
        std::cout << std::fixed << std::setprecision(3);

        if (!onlyCNY) {
            std::cout << "XAU/USD: " << gold.close << " USD/oz\n";
        }
        if (!onlyUSD) {
            if (!fx.has_value() || fx->close <= 0) {
                throw std::runtime_error("USDCNY 汇率不可用 / USDCNY unavailable");
            }
            std::cout << "USD/CNY: " << fx->close << "\n";
            std::cout << "XAU/CNY: " << (gold.close * fx->close) << " CNY/oz\n";
        }

        std::cout << "\n提示: 此程序提供参考价格，不构成投资建议。\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "错误 / Error: " << e.what() << "\n";
        return 2;
    }
}
