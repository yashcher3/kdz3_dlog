#include <iostream>
#include <string>
#include <vector>

#include "dlog/logger.hpp"

int main() {
    dlog::Logger logr;
    std::string user = "alice";

    logr.debug(DLOG_FMT("debug value {}"), 1);
    logr.info(DLOG_FMT("user {} logged in"), user);
    logr.warn(DLOG_FMT("disk usage {}%"), 93);
    logr.error(DLOG_FMT("code {} text {}"), 7, "fail");
    std::cout << "pending before flush: " << logr.pending() << '\n';
    logr.flush();
    std::cout << "pending after flush: " << logr.pending() << '\n';

    logr.setLevel(dlog::Level::Warn);
    logr.debug(DLOG_FMT("hidden {}"), 1);
    logr.info(DLOG_FMT("hidden {}"), 2);
    logr.warn(DLOG_FMT("shown {}"), 3);
    logr.error(DLOG_FMT("shown {}"), 4);
    std::cout << "pending with level Warn: " << logr.pending() << '\n';
    logr.flush();

    using dlog::log;
    log::info(DLOG_FMT("user {} logged in"), user);
    log::warn(DLOG_FMT("disk usage {}%"), 93);
    log::debug(DLOG_FMT("ids = {}"), std::vector<int>{1, 2, 3});
    log::flush();
}