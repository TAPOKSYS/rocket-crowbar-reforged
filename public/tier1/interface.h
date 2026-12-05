//========= Copyright � 1996-2005, Valve Corporation, All rights reserved. ============//




#ifndef INTERFACE_H
#define INTERFACE_H

#ifdef _WIN32
#pragma once
#endif

#ifdef _LINUX
#include <dlfcn.h>
#include <unistd.h>

#define HMODULE void *
#define GetProcAddress dlsym

#define _snprintf snprintf
#endif

class IBaseInterface
{
  public:
	virtual ~IBaseInterface() {}
};

#define CREATEINTERFACE_PROCNAME "CreateInterface"
typedef void *( *CreateInterfaceFn )( const char *pName, int *pReturnCode );
typedef void *( *InstantiateInterfaceFn )();

class InterfaceReg
{
  public:
	InterfaceReg( InstantiateInterfaceFn fn, const char *pName );

  public:
	InstantiateInterfaceFn m_CreateFn;
	const char *m_pName;

	InterfaceReg *m_pNext;
	static InterfaceReg *s_pInterfaceRegs;
};

#if defined( _STATIC_LINKED ) && defined( _SUBSYSTEM )

#endif

#if !defined( _STATIC_LINKED ) || !defined( _SUBSYSTEM )
#define EXPOSE_INTERFACE_FN( functionName, interfaceName, versionName ) \
	static InterfaceReg __g_Create##interfaceName##_reg( functionName, versionName );
#else
#define EXPOSE_INTERFACE_FN( functionName, interfaceName, versionName )               \
	namespace _SUBSYSTEM                                                              \
	{                                                                                 \
	static InterfaceReg __g_Create##interfaceName##_reg( functionName, versionName ); \
	}
#endif

#if !defined( _STATIC_LINKED ) || !defined( _SUBSYSTEM )
#define EXPOSE_INTERFACE( className, interfaceName, versionName ) \
	static void *__Create##className##_interface()                \
	{                                                             \
		return (interfaceName *)new className;                    \
	}                                                             \
	static InterfaceReg __g_Create##className##_reg( __Create##className##_interface, versionName );
#else
#define EXPOSE_INTERFACE( className, interfaceName, versionName )                                    \
	namespace _SUBSYSTEM                                                                             \
	{                                                                                                \
	static void *__Create##className##_interface()                                                   \
	{                                                                                                \
		return (interfaceName *)new className;                                                       \
	}                                                                                                \
	static InterfaceReg __g_Create##className##_reg( __Create##className##_interface, versionName ); \
	}
#endif

#if !defined( _STATIC_LINKED ) || !defined( _SUBSYSTEM )
#define EXPOSE_SINGLE_INTERFACE_GLOBALVAR( className, interfaceName, versionName, globalVarName ) \
	static void *__Create##className##interfaceName##_interface()                                 \
	{                                                                                             \
		return (interfaceName *)&globalVarName;                                                   \
	}                                                                                             \
	static InterfaceReg __g_Create##className##interfaceName##_reg( __Create##className##interfaceName##_interface, versionName );
#else
#define EXPOSE_SINGLE_INTERFACE_GLOBALVAR( className, interfaceName, versionName, globalVarName )                                  \
	namespace _SUBSYSTEM                                                                                                           \
	{                                                                                                                              \
	static void *__Create##className##interfaceName##_interface()                                                                  \
	{                                                                                                                              \
		return (interfaceName *)&globalVarName;                                                                                    \
	}                                                                                                                              \
	static InterfaceReg __g_Create##className##interfaceName##_reg( __Create##className##interfaceName##_interface, versionName ); \
	}
#endif

#if !defined( _STATIC_LINKED ) || !defined( _SUBSYSTEM )
#define EXPOSE_SINGLE_INTERFACE( className, interfaceName, versionName ) \
	static className __g_##className##_singleton;                        \
	EXPOSE_SINGLE_INTERFACE_GLOBALVAR( className, interfaceName, versionName, __g_##className##_singleton )
#else
#define EXPOSE_SINGLE_INTERFACE( className, interfaceName, versionName ) \
	namespace _SUBSYSTEM                                                 \
	{                                                                    \
	static className __g_##className##_singleton;                        \
	}                                                                    \
	EXPOSE_SINGLE_INTERFACE_GLOBALVAR( className, interfaceName, versionName, __g_##className##_singleton )
#endif


class CSysModule;

enum
{
	IFACE_OK = 0,
	IFACE_FAILED
};

#if defined( _STATIC_LINKED ) && defined( _SUBSYSTEM )

#endif

#ifdef WIN32
#define EXPORT_FUNCTION __declspec( dllexport )
#else
#define EXPORT_FUNCTION __attribute__( ( visibility( "default" ) ) )
#endif

#ifndef DLL_EXPORT
#define DLL_EXPORT EXPORT_FUNCTION
#endif

extern "C" DLL_EXPORT void *CreateInterface( const char *pName, int *pReturnCode );

extern CreateInterfaceFn Sys_GetFactoryThis( void );

extern CreateInterfaceFn Sys_GetFactory( const char *pModuleName );

struct ModuleCount_t
{
	CSysModule *m_pSysModule;
	int m_cRef;
	bool operator==( const ModuleCount_t &rhs ) const { return rhs.m_pSysModule == m_pSysModule; }
};

extern CSysModule *Sys_LoadModule( const char *pModuleName );
extern void Sys_UnloadModule( CSysModule *pModule );

extern CreateInterfaceFn Sys_GetFactory( CSysModule *pModule );

bool Sys_LoadInterface(
    const char *pModuleName,
    const char *pInterfaceVersionName,
    CSysModule **pOutModule,
    void **pOutInterface );

#endif
