#include <cstring>

#include "resolver.hpp"
#include "memory.hpp"

namespace resolver {
    c_address resolve_symbol( const char* lib, const char* symbol )
    {
        c_module module( lib );
        c_address result( module.resolve( symbol ) );

        return result;
    }
} // namespace resolver