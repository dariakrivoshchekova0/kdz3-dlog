#include <array>
#include <list>
#include <map>
#include <set>

#include "dlog/logger.hpp"

struct Counter {
    static inline int copies = 0;
    static inline int moves = 0;
    static void reset() { copies = moves = 0; }
    int value;
    bool movedFrom = false;
    explicit Counter(int v) : value(v) {}
    Counter(const Counter& o) : value(o.value) { ++copies; }
    Counter(Counter&& o) noexcept : value(o.value) { ++moves; o.movedFrom = true; }
    
    friend std::ostream& operator<<(std::ostream& os, const Counter& c) {
        return os << "C" << c.value;
    }
};

struct MoveOnly {
    std::unique_ptr<int> p;
    explicit MoveOnly(int v) : p(std::make_unique<int>(v)) {}
    friend std::ostream& operator<<(std::ostream& os, const MoveOnly& m) {
        return os << "M" << *m.p;
    }
};

struct Opaque {};

struct Range3 {
    int data[3] = {4, 5, 6};
    const int* begin() const { return data; }
    const int* end() const { return data + 3; }
};

struct Named {
    std::vector<int> v{1, 2};
    auto begin() const { return v.begin(); }
    auto end() const { return v.end(); }
    friend std::ostream& operator<<(std::ostream& os, const Named&) { return os << "Named"; }
};

int main() {
    using namespace dlog;

    std::cout << "1) Собственный Logger\n";
    Logger logg;
    logg.debug(DLOG_FMT("vector {}"), std::vector<int>{1, 2, 3});
    logg.info(DLOG_FMT("x = {}, y = {}"), 2, std::string("aaa"));
    logg.warn(DLOG_FMT("warnn {}"), "!!!");
    logg.error(DLOG_FMT("error code {}"), 1000);
    std::cout << "pending до flush: " << logg.pending() << '\n';
    logg.flush();
    std::cout << "pending после flush: " << logg.pending() << '\n';

    std::cout << "\n2) setLevel(Warn)\n";
    logg.setLevel(Level::Warn);
    logg.debug(DLOG_FMT("№ {}"), 1);
    logg.info(DLOG_FMT("№ {}"), 2);
    logg.warn(DLOG_FMT("№ {}"), 3);
    logg.error(DLOG_FMT("№ {}"), 4);
    std::cout << "pending: " << logg.pending() << '\n';
    logg.flush();

    std::cout << "\n3) log\n";
    std::string user = "alice";
    log::info(DLOG_FMT("user {} logged in"), user);
    log::warn(DLOG_FMT("disk usage {}%"), 93);
    log::debug(DLOG_FMT("ids = {}"), std::vector<int>{1, 2, 3});
    log::flush();

    std::cout << "\n4) Копирования и перемещения\n";
    Logger l;
    Counter c(1);
    const Counter cc(2);
    Counter::reset(); 
    l.info(DLOG_FMT("{}"), c);
    std::cout << "lvalue: copies=" << Counter::copies << " moves=" << Counter::moves
              << " movedFrom=" << c.movedFrom << '\n';
    Counter::reset(); 
    l.info(DLOG_FMT("{}"), cc);
    std::cout << "const: copies=" << Counter::copies << " moves=" << Counter::moves
              << " movedFrom=" << cc.movedFrom << '\n';
    Counter::reset(); 
    l.info(DLOG_FMT("{}"), Counter(2));
    std::cout << "rvalue: copies=" << Counter::copies << " moves=" << Counter::moves << '\n';
    Counter::reset(); 
    l.info(DLOG_FMT("{}"), MoveOnly(7));
    l.flush();

    std::cout << "\n5) Печать для 7.3\n";
    Logger lg;
    lg.info(DLOG_FMT("vec = {}"), std::vector<int>{1, 2, 3});
    lg.info(DLOG_FMT("{}"), std::string("text"));
    lg.info(DLOG_FMT("{}"), std::vector<std::vector<int>>{{1, 2}, {3}});
    lg.info(DLOG_FMT("{}"), std::map<int, std::string>{{1, "a"}, {2, "b"}});
    lg.info(DLOG_FMT("{}"), std::set<double>{2.5, 1.5});
    lg.info(DLOG_FMT("{}"), std::list<std::pair<int, int>>{{1, 2}});
    lg.info(DLOG_FMT("{}"), std::array<int, 2>{7, 8});
    lg.info(DLOG_FMT("{}"), std::vector<int>{});
    lg.info(DLOG_FMT("{}"), Opaque{});
    lg.info(DLOG_FMT("{}"), std::vector<Opaque>(2));
    lg.info(DLOG_FMT("{}"), Range3{});
    lg.info(DLOG_FMT("{}"), Named{});
    lg.info(DLOG_FMT("{}"), "literal");
    lg.flush();

    return 0;
}