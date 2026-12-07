#pragma once

#include <cstddef>
#include <iostream>
#include <iterator>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#define DLOG_FMT(s) \
 [] { struct F_ { static constexpr std::string_view str() { return s; } }; return F_{}; }()

namespace dlog {

enum class Level { Debug = 0, Info = 1, Warn = 2, Error = 3 };

constexpr std::size_t countPlaceholders(std::string_view s) {
    std::size_t cnt = 0;
    std::size_t idx = 0;
    while (idx + 1 < s.size()) {
        if (s[idx] == '{' && s[idx + 1] == '}') {
            ++cnt;
            idx += 2;
        } else {
            ++idx;
        }
    }
    return cnt;
}

inline const char* levelTag(Level level) {
    switch (level) {
        case Level::Debug: return "[DEBUG]";
        case Level::Info: return "[INFO]";
        case Level::Warn: return "[WARN]";
        case Level::Error: return "[ERROR]";
    }
    return "[?]";
}

class Sink {
public:
    virtual ~Sink() = default;
    virtual void write(Level level, const std::string& message) = 0;
};

class ConsoleSink : public Sink {
public:
    void write(Level level, const std::string& message) override {
        std::cout << levelTag(level) << ' ' << message << '\n';
    }
};

class StringSink : public Sink {
public:
    const std::vector<std::string>& lines() const { return lines_; }
    void clear() { lines_.clear(); }
    void write(Level level, const std::string& message) override {
        lines_.push_back(std::string(levelTag(level)) + ' ' + message);
    }

private:
    std::vector<std::string> lines_;
};

template <typename T>
auto writeValue(std::ostream& out, const T& val, int) -> decltype(out << val, void()) {
    out << val;
}

template <typename T>
void writeValue(std::ostream& out, const T&, ...) {
    out << "<?>";
}

template <typename A, typename B>
void writeValue(std::ostream& out, const std::pair<A, B>& prs, long);

template <typename T>
auto writeValue(std::ostream& out, const T& col, long)
    -> decltype(std::begin(col) != std::end(col), void());

template <typename A, typename B>
void writeValue(std::ostream& out, const std::pair<A, B>& prs, long) {
    out << '(';
    writeValue(out, prs.first, 0);
    out << ", ";
    writeValue(out, prs.second, 0);
    out << ')';
}

template <typename T>
auto writeValue(std::ostream& out, const T& col, long)
    -> decltype(std::begin(col) != std::end(col), void()) {
    out << '[';
    bool first = true;
    for (const auto& elem : col) {
        if (!first) {
            out << ", ";
        }
        first = false;
        writeValue(out, elem, 0);
    }
    out << ']';
}

class RecordBase {
public:
    explicit RecordBase(Level level) : level_(level) {}
    virtual ~RecordBase() = default;
    Level level() const { return level_; }
    virtual std::string format() const = 0;

private:
    Level level_;
};

template <typename Fmt, typename... Ts>
class Record : public RecordBase {
public:
    template <typename... Us>
    explicit Record(Level level, Us&&... vals)
        : RecordBase(level), args_(std::forward<Us>(vals)...) {}

    std::string format() const override {
        std::ostringstream out;
        constexpr std::string_view fmt = Fmt::str();
        std::size_t pos = 0;
        [[maybe_unused]] auto put = [&](const auto& val) {
            std::size_t nxt = fmt.find("{}", pos);
            out << fmt.substr(pos, nxt - pos);
            writeValue(out, val, 0);
            pos = nxt + 2;
        };
        std::apply([&](const auto&... vals) { (put(vals), ...); }, args_);
        out << fmt.substr(pos);
        return out.str();
    }

private:
    std::tuple<Ts...> args_;
};

class Logger {
public:
    explicit Logger(std::unique_ptr<Sink> sink = std::make_unique<ConsoleSink>())
        : sink_(std::move(sink)) {}

    void setLevel(Level level) { min_ = level; }

    void setSink(std::unique_ptr<Sink> sink) { sink_ = std::move(sink); }

    std::size_t pending() const { return recs_.size(); }

    template <typename Fmt, typename... Args>
    void debug(Fmt fmt, Args&&... args) {
        log(Level::Debug, fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    void info(Fmt fmt, Args&&... args) {
        log(Level::Info, fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    void warn(Fmt fmt, Args&&... args) {
        log(Level::Warn, fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    void error(Fmt fmt, Args&&... args) {
        log(Level::Error, fmt, std::forward<Args>(args)...);
    }

    void flush() {
        for (const auto& rec : recs_) {
            sink_->write(rec->level(), rec->format());
        }
        recs_.clear();
    }

private:
    template <typename Fmt, typename... Args>
    void log(Level level, Fmt, Args&&... args) {
        static_assert(countPlaceholders(Fmt::str()) == sizeof...(Args),
                      "number of arguments does not match number of {} in format string");
        if (level < min_) {
            return;
        }
        recs_.push_back(std::make_unique<Record<Fmt, std::decay_t<Args>...>>(
            level, std::forward<Args>(args)...));
    }

    std::unique_ptr<Sink> sink_;
    Level min_ = Level::Debug;
    std::vector<std::unique_ptr<RecordBase>> recs_;
};

struct log {
    static Logger& instance() {
        static Logger inst;
        return inst;
    }

    template <typename Fmt, typename... Args>
    static void debug(Fmt fmt, Args&&... args) {
        instance().debug(fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    static void info(Fmt fmt, Args&&... args) {
        instance().info(fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    static void warn(Fmt fmt, Args&&... args) {
        instance().warn(fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    static void error(Fmt fmt, Args&&... args) {
        instance().error(fmt, std::forward<Args>(args)...);
    }

    static void flush() { instance().flush(); }
};

} 