#include "logger_filter.h"

namespace Common::Logger {

const char* getLogLevelName(Level lvl) {
    switch (lvl) {
#define caseLvl(x)                                                                                 \
    case Level::x:                                                                                 \
        return #x;
        caseLvl(Trace);
        caseLvl(Debug);
        caseLvl(Info);
        caseLvl(Warning);
        caseLvl(Error);
        caseLvl(Critical);
#undef caseLvl(x)
    case Level::Count:
        break;
    default:
        break;
    }

    return "invalid";
}

const char* getLogClassName(Class cls) {
    switch (cls) {
#define caseCls(x)                                                                                 \
    case Class::x:                                                                                 \
        return #x;
        ALL_LOG_CLASSES()
#undef caseCls(x)
    case Class::Count:
        break;
    default:
        break;
    }

    return "invalid";
}

} // namespace Common::Logger