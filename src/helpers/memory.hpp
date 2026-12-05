#pragma once

#include <cstring>

#include "typedefs.hpp"
#include "arch.hpp"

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

class c_module {
public:
    c_module()  = default;
    ~c_module() = default;

    explicit c_module( str name ) : m_name( name )
    {
#if ARCH_LINUX
        m_handle = reinterpret_cast< uptr >( detail::get_module( ( name + "_srv.so" ).c_str() ) );
#else
        m_handle = reinterpret_cast< uptr >( detail::get_module( ( name + ".dll" ).c_str() ) );
#endif
    }

    uptr get()
    {
        return m_handle;
    }

    uptr resolve( str symbol )
    {
        return reinterpret_cast< uptr >( detail::get_symbol( reinterpret_cast< void* >( m_handle ), symbol.c_str() ) );
    }

    void release()
    {
        detail::release_module( reinterpret_cast< void* >( m_handle ) );
    }

private:
    str m_name;
    uptr m_handle;
};

class c_address {
public:
    c_address()  = default;
    ~c_address() = default;

    explicit c_address( void* addr )
    {
        m_addr = reinterpret_cast< uptr >( addr );
    }

    explicit c_address( const uptr addr ) : m_addr( addr )
    {
    }

    void set( uptr addr )
    {
        m_addr = addr;
    }

    void set( void* addr )
    {
        m_addr = reinterpret_cast< uptr >( addr );
    }

    bool is_null() const
    {
        return m_addr == 0x0;
    }

    uptr get_raw() const
    {
        return m_addr;
    }

    c_address deref()
    {
        m_addr = reinterpret_cast< uptr >( *reinterpret_cast< void** >( m_addr ) );
        return *this;
    }

    template< typename T >
    T get_as()
    {
        return reinterpret_cast< T >( m_addr );
    }

    template< typename R = void, typename... args >
    R call_as( args... arguments )
    {
        const auto func{ reinterpret_cast< R ( * )( args... ) >( m_addr ) };
        return func( arguments... );
    }

    template< typename R = void, typename... args >
    R call_variadic( const char *format, args... arguments )
    {
        const auto func{ reinterpret_cast< R ( * )( const char *, ... ) >( m_addr ) };
        return func( format, arguments... );
    }

    void rel2abs( const pdiff disp = 3, const pdiff ip = 7 )
    {
        const auto addr = m_addr;
        m_addr = *reinterpret_cast< i32 * >( addr + disp ) + addr + ip;
    }

    static c_address make_nullptr()
    {
        return c_address( 0u );
    }

private:
    uptr m_addr;
};