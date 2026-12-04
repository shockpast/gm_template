#include <cstring>

#include "resolver.hpp"
#include "../arch.hpp"

namespace resolver {
    namespace detail {
#if ARCH_LINUX
        struct module_info_t {
            const char* name;
            const char* path;
        };

        inline int find_module( dl_phdr_info* info, size_t, void* data )
        {
            auto* query = static_cast< module_info_t* >( data );

            if ( !info->dlpi_name || !*info->dlpi_name )
                return 0;

            const char* base = std::strrchr( info->dlpi_name, '/' );
            base = base ? base + 1 : info->dlpi_name;

            if ( std::strcmp( base, query->name ) == 0 ) {
                query->path = info->dlpi_name;
                return 1;
            }

            return 0;
        }

        inline void* get_module( const char* name )
        {
            module_info_t query { name, nullptr };

            dl_iterate_phdr( find_module, &query );

            if ( !query.path )
                return nullptr;

            return dlopen( query.path, RTLD_NOW | RTLD_NOLOAD );
        }

        inline void* get_symbol( void* module, const char* name )
        {
            return module && name
                ? dlsym( module, name )
                : nullptr;
        }

        inline void release_module( void* module )
        {
            if ( module )
                dlclose( module );
        }

#else

        inline HMODULE get_module( const char* name )
        {
            if ( !name )
                return nullptr;

            return GetModuleHandleA( name );
        }

        inline void* get_symbol( HMODULE module, const char* name )
        {
            return module && name
                ? reinterpret_cast<void*>( GetProcAddress( module, name ) )
                : nullptr;
        }

        inline void release_module( HMODULE )
        {
        }
#endif
    } // namespace detail

    void* resolve_symbol(const char* module, const char* symbol)
    {
        if ( !module || !symbol )
            return nullptr;

        auto handle = detail::get_module( module );

        if ( !handle )
            return nullptr;

        void* result = detail::get_symbol( handle, symbol );

        detail::release_module( handle );

        return result;
    }
} // namespace resolver