#include <cstring>

#include "resolver.hpp"
#include "memory.hpp"

namespace resolver {
    c_address resolve_symbol(const char* module_name, const char* symbol)
    {
        c_module module( module_name );
        c_address result( module.resolve( symbol ) );

        return result;
    }
} // namespace resolver