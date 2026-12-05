#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstring>

#include "typedefs.hpp"
#include "helpers/memory.hpp"

static c_module lua_shared( "lua_shared" );

#define VFUNC( ret, name, symbol, params, args )                                    \
    static ret name params {                                                        \
        using fn_t = ret (*) params;                                                \
        const fn_t fn = reinterpret_cast< fn_t >( lua_shared.resolve( #symbol ) );  \
        return fn args;                                                             \
    }                                                                               \

#define LUA_FUNCTION( name )                \
    static i32 name ( lua_state_t* state )  \

struct lua_state_t;

typedef i32 ( *lua_cfunction_t )( lua_state_t* state );
typedef double lua_number_t;
typedef std::ptrdiff_t lua_integer_t;

enum class lua_special : i16 {
    registry    = -10000,
    environment = -10001,
    global      = -10002,
};

enum class lua_type : i8 {
    none = -1,
    nil,
    boolean,
    lightuserdata,
    number,
    string,
    table,
    function,
    userdata,
    thread
};

class lua
{
public:
    VFUNC( void, pushvalue, lua_pushvalue, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( void, getfield, lua_getfield, ( lua_state_t* state, i32 idx, const char* k ), ( state, idx, k ) );
    VFUNC( void, setfield, lua_setfield, ( lua_state_t* state, i32 idx, const char* key ), ( state, idx, key ) );
    VFUNC( i32, gettop, lua_gettop, ( lua_state_t* state ), ( state ) );
    VFUNC( void, settop, lua_settop, ( lua_state_t* state, i32 idx ), ( state, idx ) );

    VFUNC( i32, isnumber, lua_isnumber, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( i32, isstring, lua_isstring, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( i32, iscfunction, lua_iscfunction, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( i32, isuserdata, lua_isuserdata, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( i32, type, lua_type, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( const char*, typename_, lua_typename, ( lua_state_t* state, i32 tp ), ( state, tp ) );

    VFUNC( void, createtable, lua_createtable, ( lua_state_t* state, i32 narr, i32 nrec ), ( state, narr, nrec ) );
    VFUNC( i32, typeerror, luaL_typerror, ( lua_state_t* state, i32 narg, const char* tname ), ( state, narg, tname ) );
    VFUNC( i32, argerror, luaL_argerror, ( lua_state_t* state, i32 numarg, const char* extramsg ), ( state, numarg, extramsg ) );

    VFUNC( lua_number_t, tonumber, lua_tonumber, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( lua_integer_t, tointeger, lua_tointeger, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( i32, toboolean, lua_toboolean, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( const char*, tolstring, lua_tolstring, ( lua_state_t* state, i32 idx, size_t* len ), ( state, idx, len ) );
    VFUNC( size_t, objlen, lua_objlen, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( lua_cfunction_t, tocfunction, lua_tocfunction, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( void*, touserdata, lua_touserdata, ( lua_state_t* state, i32 idx ), ( state, idx ) );

    VFUNC( void, pushnil, lua_pushnil, ( lua_state_t* state ), ( state ) );
    VFUNC( void, pushnumber, lua_pushnumber, ( lua_state_t* state, lua_number_t n ), ( state, n ) );
    VFUNC( void, pushinteger, lua_pushinteger, ( lua_state_t* state, lua_integer_t n ), ( state, n ) );
    VFUNC( void, pushlstring, lua_pushlstring, ( lua_state_t* state, const char* s, size_t l ), ( state, s, l ) );
    VFUNC( void, pushstring, lua_pushstring, ( lua_state_t* state, const char* s ), ( state, s ) );
    VFUNC( void, pushcclosure, lua_pushcclosure, ( lua_state_t* state, lua_cfunction_t cfunction, i32 n ), ( state, cfunction, n ) );
    VFUNC( void, pushboolean, lua_pushboolean, ( lua_state_t* state, i32 b ), ( state, b ) );
    VFUNC( void, pushlightuserdata, lua_pushlightuserdata, ( lua_state_t* state, void* ptr ), ( state, ptr ) );

    VFUNC( void, gettable, lua_gettable, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( void, rawget, lua_rawget, ( lua_state_t* state, i32 idx ), ( state, idx ) );
    VFUNC( void, rawgeti, lua_rawgeti, ( lua_state_t* state, i32 idx, i32 n ), ( state, idx, n ) );

public:
    inline void checktype( lua_state_t* state, i32 idx, lua_type tp )
    {
        if ( type( state, idx ) != static_cast< i32 >( tp ) )
            typeerror( state, idx, typename_( state, static_cast< i32 >( tp ) ) );
    }

    inline lua_number_t checknumber( lua_state_t* state, i32 idx )
    {
        if ( type( state, idx ) != static_cast< i32 >( lua_type::number ) )
            typeerror( state, idx, "number" );

        return tonumber( state, idx );
    }

    inline bool checkboolean( lua_state_t* state, i32 idx )
    {
        if ( type( state, idx ) != static_cast< i32 >( lua_type::boolean ) )
            typeerror( state, idx, "boolean" );

        return static_cast< bool >( toboolean( state, idx ) );
    }

    inline const char* checkstring( lua_state_t* state, i32 idx )
    {
        if ( type( state, idx ) != static_cast< i32 >( lua_type::string ) )
            typeerror( state, idx, "string" );

        return tolstring( state, idx, nullptr );
    }

    inline void pop( lua_state_t* state, i32 n = 1 )
    {
        settop( state, -(n) - 1 );
    }

    inline void pushcfunction( lua_state_t* state, lua_cfunction_t cfunction )
    {
        pushcclosure( state, cfunction, 0 );
    }

    inline void newtable( lua_state_t* state )
    {
        createtable( state, 0, 0 );
    }

    inline void setglobal( lua_state_t* state, const char* s )
    {
        setfield( state, static_cast< i32 >( lua_special::global ), s );
    }

    inline void getglobal( lua_state_t* state, const char* s )
    {
        getfield( state, static_cast< i32 >( lua_special::global ), s );
    }
};

#undef VFUNC

static lua lua;