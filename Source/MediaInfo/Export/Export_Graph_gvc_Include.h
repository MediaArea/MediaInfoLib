/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef Export_Graph_gvc_IncludeH
#define Export_Graph_gvc_IncludeH
//---------------------------------------------------------------------------

//***************************************************************************
// Needed gvc.h and cgraph.h definitions
//***************************************************************************

typedef void GVC_t;
typedef void graph_t;

//***************************************************************************
// Dynamic load stuff
//***************************************************************************

extern "C"
{

#if defined (_WIN32) || defined (WIN32)
    #if !defined(_UNICODE) && !defined(WINDOWS_UWP)
        #define GVCDLL_NAME "gvc.dll"
        #define CGRAPHDLL_NAME "cgraph.dll"
    #else //!defined(_UNICODE) && !defined(WINDOWS_UWP)
        #define GVCDLL_NAME L"gvc.dll" //With UWP, LoadPackagedLibrary() has only wide characters
        #define CGRAPHDLL_NAME L"cgraph.dll"
    #endif
#elif defined(__APPLE__) && defined(__MACH__)
    // Newest first (e.g. Graphviz 14 has libgvc 7 and libcgraph 8)
    #define GVCDLL_NAMES "libgvc.7.dylib", "libgvc.6.dylib"
    #define CGRAPHDLL_NAMES "libcgraph.8.dylib", "libcgraph.7.dylib", "libcgraph.6.dylib"
#else
    // Newest first (e.g. Graphviz 14 has libgvc 7 and libcgraph 8)
    #define GVCDLL_NAMES "libgvc.so.7", "libgvc.so.6"
    #define CGRAPHDLL_NAMES "libcgraph.so.8", "libcgraph.so.7", "libcgraph.so.6"
#endif //!defined(_WIN32) || defined (WIN32)

#ifdef MEDIAINFO_GLIBC
    #include <gmodule.h>
    static GModule* gvc_Module=NULL;
    static GModule* cgraph_Module=NULL;
#elif defined (_WIN32) || defined (WIN32)
    #undef __TEXT
    #include <windows.h>
    static HMODULE gvc_Module=NULL;
    static HMODULE cgraph_Module=NULL;
#else
    #include <dlfcn.h>
    #include <string.h>
    static void* gvc_Module=NULL;
    static void* cgraph_Module=NULL;
    static void* Library_Open(const char* Name)
    {
        static const char* const Dirs[]={"", "./", "/usr/local/lib/", "/usr/local/lib64/", "/usr/lib/", "/usr/lib64/", "/opt/homebrew/lib/"};
        for (size_t Pos=0; Pos<sizeof(Dirs)/sizeof(*Dirs); Pos++)
        {
            char Path[256];
            size_t Dir_Size=strlen(Dirs[Pos]);
            size_t Name_Size=strlen(Name);
            if (Dir_Size+Name_Size>=sizeof(Path))
                continue;
            memcpy(Path, Dirs[Pos], Dir_Size);
            memcpy(Path+Dir_Size, Name, Name_Size+1);
            void* Module=dlopen(Path, RTLD_LAZY);
            if (Module)
                return Module;
        }
        return NULL;
    }
#endif

#ifdef MEDIAINFO_GLIBC
    #define ASSIGN(_Module, _Name) \
        if (!g_module_symbol(_Module, #_Name, (gpointer*)&_Name)) \
            Error=true;
    #define DLOPEN(_Module, _Name) \
        _Module=g_module_open(_Name, G_MODULE_BIND_LAZY);
    #define DLCLOSE(_Module) \
        g_module_close(_Module);
#elif defined (_WIN32) || defined (WIN32)
    #define ASSIGN(_Module, _Name) \
        _Name=(_Module##_##_Name)GetProcAddress(_Module, #_Name); \
        if (_Name==NULL) Error=true;
    #ifdef WINDOWS_UWP
        #define DLOPEN(_Module, _Name) \
            _Module=LoadPackagedLibrary(_Name, 0);
    #else
        #define DLOPEN(_Module, _Name) \
            _Module=LoadLibrary(_Name);
    #endif //WINDOWS_UWP
    #define DLCLOSE(_Module) \
        FreeLibrary(_Module);
#else
    #define ASSIGN(_Module, _Name) \
        _Name=(_Module##_##_Name)dlsym(_Module, #_Name); \
        if (_Name==NULL) Error=true;
    #define DLOPEN(_Module, _Name) \
        _Module=Library_Open(_Name);
    #define DLCLOSE(_Module) \
        dlclose(_Module);
#endif //MEDIAINFO_GLIBC

//---------------------------------------------------------------------------
// Interface
typedef GVC_t* (*gvc_Module_gvContext)(); static gvc_Module_gvContext gvContext=NULL;
typedef int (*gvc_Module_gvFreeContext)(GVC_t*); static gvc_Module_gvFreeContext gvFreeContext=NULL;
typedef char* (*gvc_Module_gvcVersion)(GVC_t*); static gvc_Module_gvcVersion gvcVersion = NULL;
typedef char** (*gvc_Module_gvPluginList)(GVC_t*, const char*, int*); static gvc_Module_gvPluginList gvPluginList=NULL;
typedef int (*gvc_Module_gvLayout)(GVC_t*, graph_t*, const char*); static gvc_Module_gvLayout gvLayout=NULL;
typedef int (*gvc_Module_gvFreeLayout)(GVC_t*, graph_t*); static gvc_Module_gvFreeLayout gvFreeLayout=NULL;
typedef void (*gvc_Module_gvRenderData)(); static gvc_Module_gvRenderData gvRenderData=NULL;
typedef int (*gvRenderData_new)(GVC_t*, graph_t*, const char*, char**, size_t*);
typedef int (*gvRenderData_old)(GVC_t*, graph_t*, const char*, char**, unsigned int*);
typedef void (*gvc_Module_gvFreeRenderData)(char*); static gvc_Module_gvFreeRenderData gvFreeRenderData=NULL;
typedef void (*gvc_Module_gvFinalize)(GVC_t*); static gvc_Module_gvFinalize gvFinalize=NULL;
typedef graph_t* (*cgraph_Module_agmemread)(const char*); static cgraph_Module_agmemread agmemread=NULL;
typedef int (*cgraph_Module_agclose)(graph_t*); static cgraph_Module_agclose agclose=NULL;

// Optional, for loading plugins when Graphviz config file is missing
#if !defined(_WIN32) && !defined(WIN32) && !defined(MEDIAINFO_GLIBC)
    #define MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG
    typedef struct { const char* name; void* address; } lt_symlist_t;
    typedef GVC_t* (*gvc_Module_gvContextPlugins)(const lt_symlist_t*, int); static gvc_Module_gvContextPlugins gvContextPlugins=NULL;
    typedef char* (*gvc_Module_gvconfig_libdir)(GVC_t*); static gvc_Module_gvconfig_libdir gvconfig_libdir=NULL;
#endif

}

#endif
