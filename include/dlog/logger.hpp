#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include <iostream>
#include <iterator>
#include <memory>
#include <sstream>
#include <tuple>
#include <type_traits>
#include <utility>


#define DLOG_FMT(s) \
 [] { struct F_ { static constexpr std::string_view str() { return s; } }; return F_{}; }()

namespace dlog {

enum class Level { Debug = 0, Info = 1, Warn = 2, Error = 3 };
constexpr std::size_t countPlaceholders(std::string_view s) {
    std::size_t count = 0;
    for (std::size_t i = 0; i + 1 < s.size(); ++i) {
        if (s[i] == '{' && s[i + 1] == '}') {
            ++count;
            ++i;
        }
    }
    return count;
}

inline const char* writeLevel(Level level) {
    switch (level) {
        case Level::Debug: return "DEBUG";
        case Level::Info:  return "INFO";
        case Level::Warn:  return "WARN";
        case Level::Error: return "ERROR";
    }
    return "?";
}


template <typename T>
void writeValue(std::ostream& os, const T& x); 

template <typename T>
void writeValueAdd(std::ostream& os, const T&, ...) {
    os << "<?>";
}

template <typename T>
auto writeValueAdd(std::ostream& os, const T& c, long)
    -> decltype(void(std::begin(c) != std::end(c))) {
    os << '[';
    bool first = true;
    for (auto it = std::begin(c); it != std::end(c); ++it) {
        if (!first) os << ", ";
        first = false;
        writeValue(os, *it);
    }
    os << ']';
}

template <typename A, typename B>
void writeValueAdd(std::ostream& os, const std::pair<A, B>& p, long) {
    os << '(';
    writeValue(os, p.first);
    os << ", ";
    writeValue(os, p.second);
    os << ')';
}

template <typename T>
auto writeValueAdd(std::ostream& os, const T& x, int)
    -> decltype(void(os << x)) {
    os << x;
}

template <typename T>
void writeValue(std::ostream& os, const T& x) {
    writeValueAdd(os, x, 0);
}

class Sink { 
public:
    virtual ~Sink() = default;
    virtual void write(Level level, const std::string& message) = 0;
};

class ConsoleSink : public Sink { 
public:
    void write(Level level, const std::string& message) override {
        std::cout<<'['<<writeLevel(level)<<"] "<<message<<'\n';
    }
};

class StringSink : public Sink { 
public:
    void write(Level level, const std::string& message) override {
        strs_.push_back(std::string("[")+writeLevel(level)+"] "+message);
    }
    const std::vector<std::string>& lines() const {
        return strs_;
    }
    void clear() {
        strs_.clear();
    }
private:
    std::vector<std::string> strs_;
};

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
    template <typename... Args>
    explicit Record(Level level, Args&&... args)
        : RecordBase(level), args_(std::forward<Args>(args)...){}
    std::string format() const override {
        constexpr std::string_view fstr = Fmt::str();
        std::ostringstream os;
        std::size_t i = 0;
        std::apply([&](const Ts&... args) {((i = writeLiteral(os, fstr, i), writeValue(os, args)), ...);},args_);
        os << fstr.substr(i);
        return os.str();
    }
private:
    static std::size_t writeLiteral(std::ostream& os, std::string_view f, std::size_t i) {
        while (i < f.size()) {
            if (i+1 < f.size() && f[i] == '{' && f[i+1] == '}') {
                return i+2;
            }
            os << f[i];
            ++i;
        }
        return i;
    }
    std::tuple<Ts...> args_;
};


class Logger {
public:
    explicit Logger(std::unique_ptr<Sink> sink = std::make_unique<ConsoleSink>())
        : sink_(std::move(sink)) {};

    void setLevel(Level level) { ML_=level; }
    void setSink(std::unique_ptr<Sink> sink) { sink_ = std::move(sink); }
    std::size_t pending() const { return records_.size(); }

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
        for (const auto& r : records_) {
            sink_->write(r->level(), r->format());
        }
        records_.clear();
    }

private:
    template <typename Fmt, typename... Args>
    void log(Level level, Fmt, Args&&... args) {
        static_assert(countPlaceholders(Fmt::str()) == sizeof...(Args), "number of arguments does not match number of {} in format string");
        if (static_cast<int>(level) < static_cast<int>(ML_)) { return; }
        records_.push_back(std::make_unique<Record<Fmt, std::decay_t<Args>...>>(level, std::forward<Args>(args)...));
    }
    std::unique_ptr<Sink> sink_;
    Level ML_ = Level::Debug;
    std::vector<std::unique_ptr<RecordBase>> records_;
};

struct log {
    static Logger& instance() {
        static Logger log;
        return log;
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
} // namespace dlog