#pragma once

namespace resolver {
    void* resolve_symbol( const char* lib, const char* symbol );
    void* resolve_signature( const char* lib, const char* signature );
} // namespace resolver