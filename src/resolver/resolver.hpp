#pragma once

class c_address;

namespace resolver {
    c_address resolve_symbol( const char* lib, const char* symbol );
    c_address resolve_signature( const char* lib, const char* signature );
} // namespace resolver