#include <cctype>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "memory.hpp"
#include "resolver.hpp"
#include "typedefs.hpp"

namespace resolver {
    namespace detail {
        using pattern_t = std::vector< i32 >;

        pattern_t parse_signature( const char* signature )
        {
            pattern_t result;

            if ( !signature )
                return result;

            while ( *signature )
            {
                while ( std::isspace( static_cast< u8 >( *signature ) ) )
                    ++signature;

                if ( !*signature )
                    break;

                if ( *signature == '?' )
                {
                    result.push_back( -1 );

                    ++signature;

                    if ( *signature == '?' )
                        ++signature;

                    continue;
                }

                char* end = nullptr;
                const long value = std::strtol( signature, &end, 16 );

                if ( end == signature || value < 0 || value > 0xFF )
                    return {};

                result.push_back( static_cast< i32 >( value ) );

                signature = end;
            }

            return result;
        }

        void* scan( const u8* memory, usize size, const pattern_t& pattern )
        {
            if ( !memory || pattern.empty() || size < pattern.size() )
                return nullptr;

            const usize last = size - pattern.size();

            for ( usize i = 0; i <= last; ++i )
            {
                bool matched = true;

                for ( usize j = 0; j < pattern.size(); ++j )
                {
                    if ( pattern[j] != -1 && memory[i + j] != pattern[j] )
                    {
                        matched = false;
                        break;
                    }
                }

                if ( matched )
                    return const_cast< u8* >( memory + i );
            }

            return nullptr;
        }
    }

#if ARCH_LINUX
    namespace detail {
        struct scan_context_t {
            const char* module;
            const pattern_t* pattern;
            void* result;
        };

        static i32 scan_module( dl_phdr_info* info, usize, void* userdata )
        {
            auto* context = static_cast< scan_context_t* >( userdata );

            if ( !info->dlpi_name || !*info->dlpi_name )
                return 0;

            const char* name = std::strrchr( info->dlpi_name, '/' );
            name = name ? name + 1 : info->dlpi_name;

            if ( std::strcmp( name, context->module ) != 0 )
                return 0;

            for ( ElfW( Half ) i = 0; i < info->dlpi_phnum; ++i )
            {
                const auto& header = info->dlpi_phdr[i];

                if ( header.p_type != PT_LOAD )
                    continue;

                if ( !( header.p_flags & PF_X ) )
                    continue;

                auto* base = reinterpret_cast< const u8* >( info->dlpi_addr + header.p_vaddr );

                context->result = scan( base, static_cast< std::size_t >( header.p_memsz ), *context->pattern );

                if ( context->result )
                    return 1;
            }

            return 0;
        }
    }

    c_address resolve_signature( const char* module, const char* signature )
    {
        if ( !module || !signature )
            return c_address::make_nullptr();

        auto pattern = detail::parse_signature( signature );

        if ( pattern.empty() )
            return c_address::make_nullptr();

        detail::scan_context_t context { module, &pattern, nullptr };
        dl_iterate_phdr( detail::scan_module, &context );

        return c_address( context.result );
    }

#else

    address resolve_signature( const char* module, const char* signature )
    {
        if ( !module || !signature )
            return address::make_nullptr();

        auto pattern = detail::parse_signature( signature );

        if ( pattern.empty() )
            return address::make_nullptr();

        HMODULE handle = GetModuleHandleA( module );

        if ( !handle )
            return address::make_nullptr();

        auto* dos = reinterpret_cast< PIMAGE_DOS_HEADER >( handle );

        if ( dos->e_magic != IMAGE_DOS_SIGNATURE )
            return address::make_nullptr();

        auto* nt = reinterpret_cast< PIMAGE_NT_HEADERS >( reinterpret_cast< u8* >( handle ) + dos->e_lfanew );

        if ( nt->Signature != IMAGE_NT_SIGNATURE )
            return address::make_nullptr();

        auto* section = IMAGE_FIRST_SECTION( nt );

        for ( WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i )
        {
            if ( !( section[i].Characteristics & IMAGE_SCN_MEM_EXECUTE ) )
                continue;

            auto* base = reinterpret_cast< u8* >( handle ) + section[i].VirtualAddress;
            void* result = detail::scan( base, section[i].Misc.VirtualSize, pattern );

            if ( result )
                return address( result );
        }

        return address::make_nullptr();
    }

#endif
}
