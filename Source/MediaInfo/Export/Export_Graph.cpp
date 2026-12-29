/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
// Pre-compilation
#include "MediaInfo/PreComp.h"
#ifdef __BORLANDC__
    #pragma hdrstop
#endif
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Setup.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_GRAPH_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Export/Export_Graph.h"
#include "MediaInfo/File__Analyse_Automatic.h"
#include "MediaInfo/MediaInfo_Config.h"
#include "MediaInfo/OutputHelpers.h"
#include <ctime>
#include <cmath>

#ifdef MEDIAINFO_GRAPHVIZ_YES
    #ifdef MEDIAINFO_GRAPHVIZ_DLL_RUNTIME
        #include "MediaInfo/Export/Export_Graph_gvc_Include.h"
        #ifdef MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG
            #include <dirent.h>
            #include <string>
            #include <vector>
        #endif //MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG
    #else
        #include <gvc.h>
    #endif //MEDIAINFO_GRAPHVIZ_DLL_RUNTIME
#endif //MEDIAINFO_GRAPHVIZ_YES

using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
string NewLine(size_t Level)
{
    return '\n'+string(4*Level, ' ');
}

//---------------------------------------------------------------------------
string Element2Html(MediaInfo_Internal &MI, stream_t StreamKind, size_t StreamPos, string Element, string Format, string FG, string BG, string HFG, string HBG, bool HasNestedObjects=false)
{
    string ToReturn;
    ToReturn+="<table border='0' cellborder='0' cellspacing='0'>";
    ToReturn+="<tr>";
    ToReturn+="<td colspan='2' bgcolor='"+HBG+"'>";
    ToReturn+="<font color='"+HFG+"'>";
    ToReturn+="<b>"+XML_Encode(MI.Retrieve(StreamKind, StreamPos, Element, Info_Name_Text).To_UTF8())+"</b>";
    string Sub=XML_Encode(MI.Retrieve(StreamKind, StreamPos, Element, Info_Text).To_UTF8());
    if (!HasNestedObjects || Sub!="Yes")
    {
        ToReturn+="<br/>";
        if (Sub.size() && Sub[Sub.size()-1]==')')
        {
            const size_t Sub_Pos=Sub.find('(');
            if (Sub_Pos!=string::npos)
            {
                Sub.replace(Sub_Pos, 1, "<br/>");
                Sub.erase(Sub.size()-1);
            }
        }
        Text_Replace_All(Sub, " / ", "<br/>");
        ToReturn+=Sub;
    }
    ToReturn+="</font>";
    ToReturn+="</td>";
    ToReturn+="</tr>";

    for (size_t Pos=0; Pos<MI.Count_Get(StreamKind, StreamPos); Pos++)
    {
        string Name=MI.Retrieve(StreamKind, StreamPos, Pos, Info_Name).To_UTF8();
        if (Name.find(Element+" ")==0 && Text_SubString(Name, Element+" ", "").find(" ")==string::npos)
        {
            string Text=XML_Encode(MI.Retrieve(StreamKind, StreamPos, Pos, Info_Text).To_UTF8());
            Text_Replace_All(Text, " / ", "<br align='left'/>");

            if (Text.empty() ||
                Name.find(Element+" LinkedTo_")==0 ||
                Name.find(Element+" Title")==0 ||
                (Format=="ED2" && Name.find(Element+" Target")==0) ||
                (MI.Retrieve(StreamKind, StreamPos, Pos, Info_Options).To_UTF8()[InfoOption_ShowInInform]!='Y' && !MediaInfoLib::Config.Complete_Get()))
                continue;

            ToReturn+="<tr>";
            ToReturn+="<td align='text' bgcolor='"+BG+"' port='"+XML_Encode(Text_SubString(Name, Element+" ", ""))+"'>";
            ToReturn+="<font color='"+FG+"'>"+XML_Encode(MI.Retrieve(StreamKind, StreamPos, Pos, Info_Name_Text).To_UTF8())+="</font><br align='left'/>";
            ToReturn+="</td>";
            ToReturn+="<td align='text' bgcolor='"+BG+"'>";
            ToReturn+="<font color='"+FG+"'>"+Text+="</font><br align='left'/>";
            ToReturn+="</td>";
            ToReturn+="</tr>";
        }
    }
    ToReturn+="</table>";

    return ToReturn;
}

//---------------------------------------------------------------------------

#ifdef MEDIAINFO_GRAPHVIZ_YES

// gvRenderData wrapper function to handle API changes in Graphviz version 13
// Graphviz 13: Breaking: gvRenderData takes its length parameter as a size_t *.
static int gvRenderData_dispatch(GVC_t* gvc, graph_t* g, const char* format, char** result, size_t* length)
{
    int ret{};
    #ifdef MEDIAINFO_GRAPHVIZ_DLL_RUNTIME
        if (atoi(gvcVersion(gvc)) >= 13) {
            ret = ((gvRenderData_new)gvRenderData)(gvc, g, format, result, length);
        }
        else {
            unsigned int uLength{};
            ret = ((gvRenderData_old)gvRenderData)(gvc, g, format, result, &uLength);
            *length = static_cast<size_t>(uLength);
        }
    #else
        #if defined(GV_VERSION_MAJOR) && GV_VERSION_MAJOR != 0 && GV_VERSION_MAJOR < 13
            unsigned int uLength{};
            ret = gvRenderData(gvc, g, format, result, &uLength);
            *length = static_cast<size_t>(uLength);
        #else
            ret = gvRenderData(gvc, g, format, result, length);
        #endif
    #endif //MEDIAINFO_GRAPHVIZ_DLL_RUNTIME
    return ret;
}

#if defined(MEDIAINFO_GRAPHVIZ_DLL_RUNTIME) && (defined(_WIN32) || defined(WIN32)) && !defined(WINDOWS_UWP)
// Pango on Windows uses by default its Win32 font backend, which has no font fallback:
// characters not in the selected font are shown as boxes. Its fontconfig backend has fallback,
// but fontconfig complains on stderr if it finds no config file, so a minimal config is provided
// from memory in that case.
template<typename T> static T Library_Function_Get(HMODULE Module, const char* Name)
{
    return reinterpret_cast<T>(reinterpret_cast<void(*)()>(GetProcAddress(Module, Name))); // Through void(*)() for avoiding function cast type warnings
}
#ifndef LOAD_LIBRARY_SEARCH_SYSTEM32
    #define LOAD_LIBRARY_SEARCH_SYSTEM32 0x00000800
#endif
typedef void FcConfig;
typedef FcConfig* (*Fc_FcConfigCreate)();
typedef int (*Fc_FcConfigParseAndLoadFromMemory)(FcConfig*, const unsigned char*, int);
typedef int (*Fc_FcConfigBuildFonts)(FcConfig*);
typedef int (*Fc_FcConfigSetCurrent)(FcConfig*);
typedef void (*Fc_FcConfigDestroy)(FcConfig*);
static void Pango_Fontconfig_Setup()
{
    // Already configured by the user
    if (GetEnvironmentVariableW(L"PANGOCAIRO_BACKEND", NULL, 0))
        return;

    HMODULE Fc_Module=LoadLibraryW(L"fontconfig-1.dll");
    if (!Fc_Module)
        return; // No fontconfig, Win32 backend kept

    // Config file location from the user or fontconfig default config file location (etc\fonts\fonts.conf in the DLL directory or its parent if bin or lib)
    bool HasConfig=GetEnvironmentVariableW(L"FONTCONFIG_FILE", NULL, 0) || GetEnvironmentVariableW(L"FONTCONFIG_PATH", NULL, 0);
    if (!HasConfig)
    {
        wchar_t Path[MAX_PATH+1];
        DWORD Path_Size=GetModuleFileNameW(Fc_Module, Path, MAX_PATH);
        if (Path_Size && Path_Size<MAX_PATH)
        {
            Path[Path_Size]=L'\0';
            wstring Dir(Path);
            Dir.resize(Dir.find_last_of(L"\\/")+1);
            size_t Dir_Name=Dir.find_last_of(L"\\/", Dir.size()-2);
            if (Dir_Name!=wstring::npos)
            {
                wstring Name=Dir.substr(Dir_Name+1, Dir.size()-Dir_Name-2);
                if (!_wcsicmp(Name.c_str(), L"bin") || !_wcsicmp(Name.c_str(), L"lib"))
                    Dir.resize(Dir_Name+1);
            }
            HasConfig=GetFileAttributesW((Dir+L"etc\\fonts\\fonts.conf").c_str())!=INVALID_FILE_ATTRIBUTES;
        }
    }

    if (!HasConfig)
    {
        Fc_FcConfigCreate FcConfigCreate=Library_Function_Get<Fc_FcConfigCreate>(Fc_Module, "FcConfigCreate");
        Fc_FcConfigParseAndLoadFromMemory FcConfigParseAndLoadFromMemory=Library_Function_Get<Fc_FcConfigParseAndLoadFromMemory>(Fc_Module, "FcConfigParseAndLoadFromMemory");
        Fc_FcConfigBuildFonts FcConfigBuildFonts=Library_Function_Get<Fc_FcConfigBuildFonts>(Fc_Module, "FcConfigBuildFonts");
        Fc_FcConfigSetCurrent FcConfigSetCurrent=Library_Function_Get<Fc_FcConfigSetCurrent>(Fc_Module, "FcConfigSetCurrent");
        Fc_FcConfigDestroy FcConfigDestroy=Library_Function_Get<Fc_FcConfigDestroy>(Fc_Module, "FcConfigDestroy");
        bool FcConfigSetCurrent_References=GetProcAddress(Fc_Module, "FcConfigReference")!=NULL; // fontconfig 2.13.91+
        if (!FcConfigCreate || !FcConfigParseAndLoadFromMemory || !FcConfigBuildFonts || !FcConfigSetCurrent || !FcConfigDestroy)
        {
            FreeLibrary(Fc_Module);
            return; // Too old fontconfig, Win32 backend kept
        }

        string Config=
            "<?xml version=\"1.0\"?>"
            "<fontconfig>"
            "<dir>WINDOWSFONTDIR</dir>";
        wchar_t LocalAppData[MAX_PATH+1];
        DWORD LocalAppData_Size=GetEnvironmentVariableW(L"LOCALAPPDATA", LocalAppData, MAX_PATH+1);
        if (LocalAppData_Size && LocalAppData_Size<=MAX_PATH)
        {
            const string UserFonts=Variant(LocalAppData).To_UTF8()+"\\Microsoft\\Windows\\Fonts";
            Config+="<dir>"+XML_Encode(UserFonts)+"</dir>"; // Fonts installed for the current user
        }
        Config+=
            "<cachedir>LOCAL_APPDATA_FONTCONFIG_CACHE</cachedir>"
            "<alias binding=\"same\"><family>serif</family><prefer><family>Times New Roman</family></prefer></alias>"
            "<alias binding=\"same\"><family>sans-serif</family><prefer><family>Arial</family></prefer></alias>"
            "<alias binding=\"same\"><family>monospace</family><prefer><family>Courier New</family></prefer></alias>"
            "<alias binding=\"same\"><family>Times</family><prefer><family>Times New Roman</family></prefer></alias>"
            "<alias binding=\"same\"><family>Helvetica</family><prefer><family>Arial</family></prefer></alias>"
            "<alias binding=\"same\"><family>Courier</family><prefer><family>Courier New</family></prefer></alias>"
            "</fontconfig>";

        FcConfig* Fc_Config=FcConfigCreate();
        if (!Fc_Config)
        {
            FreeLibrary(Fc_Module);
            return;
        }
        if (!FcConfigParseAndLoadFromMemory(Fc_Config, (const unsigned char*)Config.c_str(), 1)
         || !FcConfigBuildFonts(Fc_Config)
         || !FcConfigSetCurrent(Fc_Config))
        {
            FcConfigDestroy(Fc_Config);
            FreeLibrary(Fc_Module);
            return;
        }
        if (FcConfigSetCurrent_References)
            FcConfigDestroy(Fc_Config); // Reference kept by fontconfig as the current config
        // Fc_Module is not freed, it is now used by the current config
    }

    // Pango reads the C runtime environment, the one of the shared Universal CRT, which may not be ours (static C runtime)
    typedef int (*Crt__wputenv_s)(const wchar_t*, const wchar_t*);
    HMODULE Crt_Module=LoadLibraryExW(L"ucrtbase.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    Crt__wputenv_s Crt_wputenv_s=Crt_Module?Library_Function_Get<Crt__wputenv_s>(Crt_Module, "_wputenv_s"):NULL;
    if (!Crt_wputenv_s || Crt_wputenv_s(L"PANGOCAIRO_BACKEND", L"fc"))
        SetEnvironmentVariableW(L"PANGOCAIRO_BACKEND", L"fc");
    // Crt_Module is not freed, it is used by Pango
}
#endif

static bool gvPlugin_IsAvailable(GVC_t* gvc, const char* Kind, const char* Name)
{
    bool ToReturn=false;
    int List_Size=0;
    // Graphviz 9: Breaking: The str parameter from gvPluginList has been removed.
    // Ubuntu etc. are still version 2 until 26.04 (R) where it is updated to version 14
    #if !defined(MEDIAINFO_GRAPHVIZ_DLL_RUNTIME) && defined(GV_VERSION_MAJOR) && GV_VERSION_MAJOR != 0 && GV_VERSION_MAJOR < 9
        char** List=gvPluginList(gvc, Kind, &List_Size, nullptr);
    #else
        char** List=gvPluginList(gvc, Kind, &List_Size);
    #endif
    for (int Pos=0; Pos<List_Size; Pos++) {
        if (!strcmp(List[Pos], Name))
            ToReturn=true;

        gvFreeRenderData(List[Pos]); // Make use of `gvFreeRenderData` to call Graphviz's internal `free` to prevent ucrt mismatch
    }
    if (List_Size)
        gvFreeRenderData(reinterpret_cast<char*>(List)); // Make use of `gvFreeRenderData` to call Graphviz's internal `free` to prevent ucrt mismatch
    return ToReturn;
}

#ifdef MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG
// Graphviz finds its plugins from a config file created by "dot -c" (e.g. by the graphviz package of Linux distributions),
// the library and its plugins may be installed without it, so the needed plugins are loaded directly in that case
static const lt_symlist_t* gvPlugins_Load(GVC_t* gvc)
{
    if (!gvContextPlugins || !gvconfig_libdir)
        return nullptr;
    const char* LibDir=gvconfig_libdir(gvc);
    if (!LibDir || !*LibDir)
        return nullptr;
    vector<string> Files;
    DIR* Dir=opendir(LibDir);
    if (!Dir)
        return nullptr;
    while (dirent* Entry=readdir(Dir))
        Files.push_back(Entry->d_name);
    closedir(Dir);

    static const char* const Names[]={"core", "dot_layout", "pango"}; // pango is optional, for svg:cairo
    static const size_t Names_Size=sizeof(Names)/sizeof(*Names);
    static string Symbols[Names_Size];
    static lt_symlist_t Plugins[Names_Size+1]={}; // Ending with an empty entry
    size_t Plugins_Size=0;
    for (size_t i=0; i<Names_Size; i++)
    {
        string Prefix=string("libgvplugin_")+Names[i]+'.';
        Symbols[i]=string("gvplugin_")+Names[i]+"_LTX_library";
        for (size_t j=0; j<Files.size(); j++)
        {
            const string& File=Files[j];
            if (File.compare(0, Prefix.size(), Prefix) || (File.find(".so")==string::npos && File.find(".dylib")==string::npos))
                continue;
            void* Module=dlopen((string(LibDir)+'/'+File).c_str(), RTLD_LAZY);
            if (!Module)
                continue;
            void* Library=dlsym(Module, Symbols[i].c_str());
            if (!Library)
            {
                dlclose(Module);
                continue;
            }
            Plugins[Plugins_Size].name=Symbols[i].c_str();
            Plugins[Plugins_Size].address=Library;
            Plugins_Size++;
            break; // Module is not closed, it is used by Graphviz
        }
        if (i<2 && Plugins_Size<=i)
            return nullptr; // core and dot_layout are needed
    }
    return Plugins;
}
#endif //MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG

string Dot2Svg(const string& Dot)
{
    string ToReturn;
    GVC_t* Context{};
    graph_t* Graph{};
    char* Buffer{};
    size_t Size{};
    bool Cairo{};

    if (!Export_Graph::Load())
        return ToReturn;

    if (Dot.empty())
       return ToReturn;

    #if defined(MEDIAINFO_GRAPHVIZ_DLL_RUNTIME) && (defined(_WIN32) || defined(WIN32)) && !defined(WINDOWS_UWP)
        static const bool Pango_Fontconfig_IsSetup=(Pango_Fontconfig_Setup(), true); // Once per process, before the first Pango font map creation
        (void)Pango_Fontconfig_IsSetup;
    #endif

    Context=gvContext();
    if (!Context)
        return ToReturn;

    #ifdef MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG
        if (!gvPlugin_IsAvailable(Context, "layout", "dot"))
        {
            static const lt_symlist_t* const Plugins=gvPlugins_Load(Context); // Once per process
            if (Plugins)
            {
                gvFinalize(Context);
                gvFreeContext(Context);
                Context=gvContextPlugins(Plugins, 0);
                if (!Context)
                    return ToReturn;
            }
        }
    #endif //MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG

    Cairo=gvPlugin_IsAvailable(Context, "render", "cairo");

    Graph=agmemread(Dot.c_str()); 
    if (!Graph)
    {
        gvFinalize(Context);
        gvFreeContext(Context);
        return ToReturn;
    }

    if (gvLayout(Context, Graph, "dot")!=0)
    {
        agclose(Graph);
        gvFinalize(Context);
        gvFreeContext(Context);
        return ToReturn;
    }

    gvRenderData_dispatch(Context, Graph, Cairo ? "svg:cairo" : "svg", &Buffer, &Size);

    if (Buffer && Size)
        ToReturn=Buffer;

    gvFreeRenderData(Buffer);
    gvFreeLayout(Context, Graph);
    agclose(Graph);
    gvFinalize(Context);
    gvFreeContext(Context);

    return ToReturn;
}
#endif //MEDIAINFO_GRAPHVIZ_YES

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
Export_Graph::Export_Graph ()
{
}

//---------------------------------------------------------------------------
Export_Graph::~Export_Graph ()
{
}


//***************************************************************************
// Dynamic load stuff
//***************************************************************************

bool Export_Graph::Load()
{
    //TODO: detect if graphviz library is usable
    #if defined(MEDIAINFO_GRAPHVIZ_YES) && defined(MEDIAINFO_GRAPHVIZ_DLL_RUNTIME)
        if (!gvc_Module)
        {
            #if defined (_WIN32) || defined (WIN32)
                DLOPEN(gvc_Module, GVCDLL_NAME)
            #else
                static const char* const gvc_Names[]={GVCDLL_NAMES};
                for (size_t Pos=0; !gvc_Module && Pos<sizeof(gvc_Names)/sizeof(*gvc_Names); Pos++)
                {
                    DLOPEN(gvc_Module, gvc_Names[Pos])
                }
            #endif
            if (!gvc_Module)
                return false;

            bool Error=false;
            ASSIGN(gvc_Module, gvContext)
            ASSIGN(gvc_Module, gvFreeContext)
            ASSIGN(gvc_Module, gvcVersion)
            ASSIGN(gvc_Module, gvPluginList)
            ASSIGN(gvc_Module, gvLayout)
            ASSIGN(gvc_Module, gvFreeLayout)
            ASSIGN(gvc_Module, gvRenderData)
            ASSIGN(gvc_Module, gvFreeRenderData)
            ASSIGN(gvc_Module, gvFinalize)
            if (Error)
            {
                DLCLOSE(gvc_Module);
                return false;
            }
            #ifdef MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG
                gvContextPlugins=(gvc_Module_gvContextPlugins)dlsym(gvc_Module, "gvContextPlugins");
                gvconfig_libdir=(gvc_Module_gvconfig_libdir)dlsym(gvc_Module, "gvconfig_libdir");
            #endif //MEDIAINFO_GRAPHVIZ_PLUGINS_WITHOUTCONFIG
        }

        if (!cgraph_Module)
        {
            #if defined (_WIN32) || defined (WIN32)
                DLOPEN(cgraph_Module, CGRAPHDLL_NAME)
            #else
                static const char* const cgraph_Names[]={CGRAPHDLL_NAMES};
                for (size_t Pos=0; !cgraph_Module && Pos<sizeof(cgraph_Names)/sizeof(*cgraph_Names); Pos++)
                {
                    DLOPEN(cgraph_Module, cgraph_Names[Pos])
                }
            #endif
            if (!cgraph_Module)
            {
                DLCLOSE(gvc_Module);
                return false; 
            }

            bool Error=false;
            ASSIGN(cgraph_Module, agmemread)
            ASSIGN(cgraph_Module, agclose)
            if (Error)
            {
                DLCLOSE(gvc_Module);
                DLCLOSE(cgraph_Module);
                return false;
            }
        }
        return true;
    #elif defined(MEDIAINFO_GRAPHVIZ_YES)
        return true;
    #else
        return false;
    #endif //defined(MEDIAINFO_GRAPHVIZ_YES) && defined(MEDIAINFO_GRAPHVIZ_DLL_RUNTIME)
}

//***************************************************************************
// Generators
//***************************************************************************

#define OBJECT_START(NAME, COUNTER, FOREGROUND_COLOR, BACKGROUND_COLOR, TITLE_FOREGROUND_COLOR, TITLE_BACKGROUND_COLOR) \
    {\
        Temp+=NewLine(Level++)+"rank=same {"; \
        size_t NAME##s=MI.Retrieve(Stream_Audio, StreamPos, COUNTER, Info_Text).To_int64u(); \
        if (NAME##s) Empty=false; \
        for (size_t NAME##Pos=NAME##s; NAME##Pos; NAME##Pos--) \
        {\
            string Object=#NAME+Ztring::ToZtring(NAME##Pos-1).To_UTF8(); \
            Temp+=NewLine(Level++)+Stream+"_"+Object+" ["; \
            Temp+=NewLine(Level)+"shape=plaintext"; \
            Temp+=NewLine(Level)+"label=<"; \
            Temp+=Element2Html(MI, Stream_Audio, StreamPos, Object, Format, FOREGROUND_COLOR, BACKGROUND_COLOR, TITLE_FOREGROUND_COLOR, TITLE_BACKGROUND_COLOR, true); \
            Temp+=">";\
            Temp+=NewLine(--Level)+"]";

#define OBJECT_LINK_TO(NAME, COLOR) \
            { \
                const vector<string> Linked##NAME##s=Text_Split(MI.Retrieve(Stream_Audio, StreamPos, Object+" LinkedTo_" #NAME "_Pos", Info_Text).To_UTF8(), " + "); \
                for (size_t NAME##Pos=0; NAME##Pos<Linked##NAME##s.size(); NAME##Pos++) \
                    Relations.push_back(relation(Stream+"_"+Object, Stream+"_" #NAME+Linked##NAME##s[NAME##Pos], "[color=\"" COLOR "\"]")); \
            }

#define OBJECT_LINK_TO2(NAME, NAME2, COLOR) \
            { \
                const vector<string> Linked##NAME##s=Text_Split(MI.Retrieve(Stream_Audio, StreamPos, Object+" LinkedTo_" #NAME2 "_Pos", Info_Text).To_UTF8(), " + "); \
                for (size_t NAME##Pos=0; NAME##Pos<Linked##NAME##s.size(); NAME##Pos++) \
                    Relations.push_back(relation(Stream+"_"+Object, Stream+"_" #NAME+Linked##NAME##s[NAME##Pos], "[color=\"" COLOR "\", style=\"dashed\"]")); \
            }

#define OBJECT_END() \
        } \
        Temp+=NewLine(--Level)+"}"; \
    }

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_AC4_YES)
string Export_Graph::Ac4_Graph(MediaInfo_Internal &MI, size_t StreamPos, size_t Level)
{
    string ToReturn;
    if (MI.Retrieve(Stream_Audio, StreamPos, Audio_Format)!="AC-4")
        return ToReturn;

    string Format="AC4";

    vector<relation> Relations;
    string Stream=MI.Retrieve(Stream_Audio, StreamPos, "StreamKind").To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();
    int8u Version=Variant::From_Text(Text_SubString(MI.Retrieve(Stream_Audio, StreamPos, "Format_Version", Info_Text).To_UTF8(), "Version ", "")).To_int8u();

    bool Empty=true;
    string Temp;

    Temp+=NewLine(Level++)+"subgraph cluster_"+Ztring::ToZtring(StreamPos).To_UTF8()+" {";
    Temp+=NewLine(Level)+"label=<<b>"+MI.Retrieve(Stream_Audio, StreamPos, "StreamKind/String").To_UTF8();
    if (!MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").empty())
        Temp+=" "+MediaInfoLib::Config.Language_Get(__T("  Config_Text_NumberTag")).To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();
    Temp+=" ("+MI.Retrieve(Stream_Audio, StreamPos, Audio_Format).To_UTF8()+")</b>>";

    OBJECT_START(Presentation, "NumberOfPresentations", "#000000", "#c5cae9", "#ffffff", "#303f9f")
    if (Version<2)
        OBJECT_LINK_TO(Substream,  "#c5cae9")
    else
        OBJECT_LINK_TO(Group,  "#c5cae9")
    OBJECT_END()

    if (Version>=2)
    {
        OBJECT_START(Group, "NumberOfGroups", "#000000", "#bbdefb", "#ffffff", "#1976d2")
        OBJECT_LINK_TO(Substream,  "#bbdefb")
        OBJECT_END()
    }

    OBJECT_START(Substream, "NumberOfSubstreams", "#000000", "#b3e5fc", "#ffffff", "#0288d1")
    OBJECT_END()

    for (size_t Pos=0; Pos<Relations.size(); Pos++)
        Temp+=NewLine(Level)+Relations[Pos].Src+"--"+Relations[Pos].Dst+" "+Relations[Pos].Opts;

    Temp+=NewLine(--Level)+"}";

    if (!Empty)
        ToReturn+=Temp;

    return ToReturn;
}
#endif //defined(MEDIAINFO_AC4_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_DOLBYE_YES)
string Export_Graph::Ed2_Graph(MediaInfo_Internal &MI, size_t StreamPos, size_t Level)
{
    string ToReturn;
    if (MI.Retrieve(Stream_Audio, StreamPos, Audio_Format)!="Dolby ED2")
        return ToReturn;

    string Format="ED2";

    vector<relation> Relations;
    string Stream=MI.Retrieve(Stream_Audio, StreamPos, "StreamKind").To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();

    bool Empty=true;
    string Temp;

    Temp+=NewLine(Level++)+"subgraph cluster_"+Ztring::ToZtring(StreamPos).To_UTF8()+" {";
    Temp+=NewLine(Level)+"label=<<b>"+MI.Retrieve(Stream_Audio, StreamPos, "StreamKind/String").To_UTF8();
    if (!MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").empty())
        Temp+=" "+MediaInfoLib::Config.Language_Get(__T("  Config_Text_NumberTag")).To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();
    Temp+=" ("+MI.Retrieve(Stream_Audio, StreamPos, Audio_Format).To_UTF8()+")</b>>";

    OBJECT_START(Presentation, "NumberOfPresentations", "#000000", "#c5cae9", "#ffffff", "#303f9f")
    OBJECT_END()

    // Targets
    {
        Temp+=NewLine(Level++)+"rank=same {";
        size_t Presentations=MI.Retrieve(Stream_Audio, StreamPos,"NumberOfPresentations", Info_Text).To_int64u();
        for (size_t PresentationPos=Presentations; PresentationPos; PresentationPos--)
        {
            string Object="Presentation"+Ztring::ToZtring(PresentationPos-1).To_UTF8();
            size_t Targets=MI.Retrieve(Stream_Audio, StreamPos, Object+" NumberOfTargets", Info_Text).To_int64u();
            for (size_t TargetPos=Targets; TargetPos; TargetPos--)
            {
                string SubObject="Target"+Ztring::ToZtring(TargetPos-1).To_UTF8();
                Temp+=NewLine(Level++)+Stream+"_"+Object+"_"+SubObject+" [";
                Temp+=NewLine(Level)+"shape=plaintext";
                Temp+=NewLine(Level)+"label=<";
                Temp+=Element2Html(MI, Stream_Audio, StreamPos, Object + " " + SubObject, "#000000", Format, "#bbdefb", "#ffffff", "#1976d2");
                Temp+=">";
                Temp+=NewLine(--Level)+"]";

                Relations.push_back(relation(Stream+"_"+Object, Stream+"_"+Object+"_"+SubObject, "[color=\"#c5cae9\"]"));

                const vector<string> LinkedBeds=Text_Split(MI.Retrieve(Stream_Audio, StreamPos, Object+" "+SubObject+" LinkedTo_Bed_Pos", Info_Text).To_UTF8(), " + ");
                for (size_t BedPos=0; BedPos<LinkedBeds.size(); BedPos++)
                {
                    if (LinkedBeds[BedPos].find("-", 0)==string::npos)
                        Relations.push_back(relation(Stream+"_"+Object+"_"+SubObject, Stream+"_Bed"+LinkedBeds[BedPos], "[color=\"#bbdefb\"]"));
                    else
                    {
                        string Bed=Text_SubString(LinkedBeds[BedPos], "", "-");
                        string Alt=Text_SubString(LinkedBeds[BedPos], "-", "");
                        Relations.push_back(relation(Stream+"_"+Object+"_"+SubObject, Stream+"_Bed"+Bed+":Alt"+Alt, "[color=\"#bbdefb\"]"));
                    }
                }

                const vector<string> LinkedObjects=Text_Split(MI.Retrieve(Stream_Audio, StreamPos, Object+" "+SubObject+" LinkedTo_Object_Pos", Info_Text).To_UTF8(), " + ");
                for (size_t ObjectPos=0; ObjectPos<LinkedObjects.size(); ObjectPos++)
                {
                    if (LinkedObjects[ObjectPos].find("-", 0)==string::npos)
                        Relations.push_back(relation(Stream+"_"+Object+"_"+SubObject, Stream+"_Object"+LinkedObjects[ObjectPos], "[color=\"#bbdefb\"]"));
                    else
                    {
                        string Obj=Text_SubString(LinkedObjects[ObjectPos], "", "-");
                        string Alt=Text_SubString(LinkedObjects[ObjectPos], "-", "");
                        Relations.push_back(relation(Stream+"_"+Object+"_"+SubObject, Stream+"_Object"+Obj+":Alt"+Alt, "[color=\"#bbdefb\"]"));
                    }
                }
            }
        }
        Temp+=NewLine(--Level)+"}";
    }



    OBJECT_START(Bed, "NumberOfBeds", "#000000", "#b3e5fc", "#ffffff", "#0288d1")
    OBJECT_END()

    // Beds Alts
    {
        Temp+=NewLine(Level++)+"rank=same {";
        size_t Beds=MI.Retrieve(Stream_Audio, StreamPos,"NumberOfBeds", Info_Text).To_int64u();
        for (size_t BedPos=Beds; BedPos; BedPos--)
        {
            string Object="Bed"+Ztring::ToZtring(BedPos-1).To_UTF8();
            size_t Alts=MI.Retrieve(Stream_Audio, StreamPos, Object+" NumberOfAlts", Info_Text).To_int64u();
            for (size_t AltPos=Alts; AltPos; AltPos--)
            {
                string SubObject="Alt"+Ztring::ToZtring(AltPos-1).To_UTF8();
                Temp+=NewLine(Level++)+Stream+"_"+Object+"_"+SubObject+" [";
                Temp+=NewLine(Level)+"shape=plaintext";
                Temp+=NewLine(Level)+"label=<";
                Temp+=Element2Html(MI, Stream_Audio, StreamPos, Object + " " + SubObject, Format, "#000000", "#b2ebf2", "#ffffff", "#00796b");
                Temp+=">";
                Temp+=NewLine(--Level)+"]";

                Relations.push_back(relation(Stream+"_"+Object, Stream+"_"+Object+"_"+SubObject, "[color=\"#b3e5fc\"]"));
            }
        }
        Temp+=NewLine(--Level)+"}";
    }

    OBJECT_START(Object, "NumberOfObjects", "#000000", "#b3e5fc", "#ffffff", "#0288d1")
    OBJECT_END()

    // Objects Alts
    {
        Temp+=NewLine(Level++)+"rank=same {";
        size_t Objects=MI.Retrieve(Stream_Audio, StreamPos,"NumberOfObjects", Info_Text).To_int64u();
        for (size_t ObjectPos=Objects; ObjectPos; ObjectPos--)
        {
            string Object="Object"+Ztring::ToZtring(ObjectPos-1).To_UTF8();
            size_t Alts=MI.Retrieve(Stream_Audio, StreamPos, Object+" NumberOfAlts", Info_Text).To_int64u();
            for (size_t AltPos=Alts; AltPos; AltPos--)
            {
                string SubObject="Alt"+Ztring::ToZtring(AltPos-1).To_UTF8();
                Temp+=NewLine(Level++)+Stream+"_"+Object+"_"+SubObject+" [";
                Temp+=NewLine(Level)+"shape=plaintext";
                Temp+=NewLine(Level)+"label=<";
                Temp+=Element2Html(MI, Stream_Audio, StreamPos, Object + " " + SubObject, Format, "#000000", "#b2dfdb", "#ffffff", "#0288d1");
                Temp+=">";
                Temp+=NewLine(--Level)+"]";

                Relations.push_back(relation(Stream+"_"+Object, Stream+"_"+Object+"_"+SubObject, "[color=\"#b2ebf2\"]"));
            }
        }
        Temp+=NewLine(--Level)+"}";
    }

    for (size_t Pos=0; Pos<Relations.size(); Pos++)
        Temp+=NewLine(Level)+Relations[Pos].Src+"--"+Relations[Pos].Dst+" "+Relations[Pos].Opts;

    Temp+=NewLine(--Level)+"}";

    if (!Empty)
        ToReturn+=Temp;

    return ToReturn;
}
#endif //defined(MEDIAINFO_DOLBYE_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_ADM_YES)
string Export_Graph::Adm_Graph(MediaInfo_Internal &MI, size_t StreamPos, size_t Level)
{
    string ToReturn;
    if (MI.Retrieve(Stream_Audio, StreamPos, "Metadata_Format").To_UTF8().find("ADM, ", 0)!=0
     && MI.Retrieve(Stream_Audio, StreamPos, "Metadata_Format").To_UTF8().find("S-ADM, ", 0)!=0
     && MI.Retrieve(Stream_Audio, StreamPos, "Format")!="MGA"
     && MI.Retrieve(Stream_Audio, StreamPos, "Format")!="IAB")
        return ToReturn;

    string Format="ADM";

    vector<relation> Relations;
    string Stream=MI.Retrieve(Stream_Audio, StreamPos, "StreamKind").To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();

    bool Empty=true;
    string Temp;

    Temp+=NewLine(Level++)+"subgraph cluster_"+Ztring::ToZtring(StreamPos).To_UTF8()+" {";
    Temp+=NewLine(Level)+"label=<<b>"+MI.Retrieve(Stream_Audio, StreamPos, "StreamKind/String").To_UTF8();
    if (!MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").empty())
        Temp+=" "+MediaInfoLib::Config.Language_Get(__T("  Config_Text_NumberTag")).To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();
    Temp+=" ("+MI.Retrieve(Stream_Audio, StreamPos, Audio_Format).To_UTF8()+")</b>>";

    OBJECT_START(Programme, "NumberOfProgrammes", "#000000", "#c5cae9", "#ffffff", "#303f9f")
    OBJECT_LINK_TO(Content, "#c5cae9")
    OBJECT_LINK_TO(PackFormat, "#c5cae9")
    OBJECT_END()

    OBJECT_START(Content, "NumberOfContents", "#000000", "#bbdefb", "#ffffff", "#1976d2")
    OBJECT_LINK_TO(Object, "#bbdefb")
    OBJECT_END()

    OBJECT_START(Object, "NumberOfObjects", "#000000", "#b3e5fc", "#ffffff", "#0288d1")
    OBJECT_LINK_TO(Object, "black")
    OBJECT_LINK_TO2(Object, ComplementaryObject, "black")
    OBJECT_LINK_TO(PackFormat, "#b3e5fc")
    if (MediaInfoLib::Config.Graph_Adm_ShowTrackUIDs_Get())
        OBJECT_LINK_TO(TrackUID, "#b3e5fc")
    OBJECT_END()

    if (MediaInfoLib::Config.Graph_Adm_ShowTrackUIDs_Get())
    {
        OBJECT_START(TrackUID, "NumberOfTrackUIDs", "#000000", "#b2ebf2", "#ffffff", "#0097a7")
        OBJECT_LINK_TO(PackFormat, "#b2ebf2")
        OBJECT_LINK_TO(TrackFormat, "#b2ebf2")
        OBJECT_END()

        OBJECT_START(TrackFormat, "NumberOfTrackFormats", "#000000", "#b2dfdb", "#ffffff", "#00796b")
        OBJECT_LINK_TO(StreamFormat,  "#b2dfdb")
        OBJECT_END()

        OBJECT_START(StreamFormat, "NumberOfStreamFormats", "#000000", "#c8e6c9", "#ffffff", "#388e3c")
        OBJECT_LINK_TO(ChannelFormat, "#c8e6c9")
        OBJECT_LINK_TO(PackFormat, "#c8e6c9")
        OBJECT_LINK_TO(TrackFormat, "#c8e6c9")
        OBJECT_END()
    }

    OBJECT_START(PackFormat, "NumberOfPackFormats", "#000000", "#dcedc8", "#ffffff", "#689f38")
    if (MediaInfoLib::Config.Graph_Adm_ShowChannelFormats_Get())
        OBJECT_LINK_TO(ChannelFormat, "#dcedc8")
    OBJECT_END()

    if (MediaInfoLib::Config.Graph_Adm_ShowChannelFormats_Get())
    {
        OBJECT_START(ChannelFormat, "NumberOfChannelFormats", "#000000", "#f0f4c3", "#ffffff", "#afb42b")
        OBJECT_END()
    }

    for (size_t Pos=0; Pos<Relations.size(); Pos++)
        Temp+=NewLine(Level)+Relations[Pos].Src+"--"+Relations[Pos].Dst+" "+Relations[Pos].Opts;

    Temp+=NewLine(--Level)+"}";

    if (!Empty)
        ToReturn+=Temp;

    return ToReturn;
}
#endif //defined(MEDIAINFO_ADM_YES)

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_MPEGH3DA_YES)
string Export_Graph::Mpegh3da_Graph(MediaInfo_Internal &MI, size_t StreamPos, size_t Level)
{
    string ToReturn;
    if (MI.Retrieve(Stream_Audio, StreamPos, Audio_Format)!="MPEG-H 3D Audio")
        return ToReturn;

    string Format="MPEG3DA";

    vector<relation> Relations;
    string Stream=MI.Retrieve(Stream_Audio, StreamPos, "StreamKind").To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();

    bool Empty=true;
    string Temp;

    Temp+=NewLine(Level++)+"subgraph cluster_"+Ztring::ToZtring(StreamPos).To_UTF8()+" {";
    Temp+=NewLine(Level)+"label=<<b>"+MI.Retrieve(Stream_Audio, StreamPos, "StreamKind/String").To_UTF8();
    if (!MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").empty())
        Temp+=" "+MediaInfoLib::Config.Language_Get(__T("  Config_Text_NumberTag")).To_UTF8()+MI.Retrieve(Stream_Audio, StreamPos, "StreamKindPos").To_UTF8();
    Temp+=" ("+MI.Retrieve(Stream_Audio, StreamPos, Audio_Format).To_UTF8()+")</b>>";

    OBJECT_START(SwitchGroup, "SwitchGroupCount", "#000000", "#c5cae9", "#ffffff", "#303f9f")
    OBJECT_LINK_TO(Group, "#c5cae9")
    OBJECT_END()

    OBJECT_START(Group, "GroupCount", "#000000", "#bbdefb", "#ffffff", "#1976d2")
    OBJECT_LINK_TO(SignalGroup, "#bbdefb")
    OBJECT_END()

    OBJECT_START(SignalGroup, "SignalGroupCount", "#000000", "#b3e5fc", "#ffffff", "#0288d1")
    OBJECT_END()

    for (size_t Pos=0; Pos<Relations.size(); Pos++)
        Temp+=NewLine(Level)+Relations[Pos].Src+"--"+Relations[Pos].Dst+" "+Relations[Pos].Opts;

    Temp+=NewLine(--Level)+"}";

    if (!Empty)
        ToReturn+=Temp;

    return ToReturn;
}
#endif //defined(MEDIAINFO_MPEGH3DA_YES)

//***************************************************************************
// Input
//***************************************************************************

//---------------------------------------------------------------------------
Ztring Export_Graph::Transform(MediaInfo_Internal &MI, Export_Graph::graph Graph, Export_Graph::format Format)
{
    string ToReturn;
    size_t Level=1;

    bool ExpandSub_Old=MI.Config.File_ExpandSubs_Get();
    MI.Config.File_ExpandSubs_Set(false);

    string FileName;
    if (!(MediaInfoLib::Config.Inform_HideEnvironment_Get() && Field_IsEnvironment(MI, Stream_General, General_FileNameExtension)))
        FileName=XML_Encode(MI.Retrieve(Stream_General, 0, General_FileNameExtension).To_UTF8());
    if (FileName.empty())
        FileName="&nbsp;";

    ToReturn+="graph {";
    ToReturn+=NewLine(Level)+"color=\"#1565c0\"";
    ToReturn+=NewLine(Level)+"fontcolor=\"#1565c0\"";
    ToReturn+=NewLine(Level)+"labelloc=t";
    ToReturn+=NewLine(Level)+"label=<<b>"+FileName+"</b>>";

    string Temp;
    #if !defined(MEDIAINFO_AC4_YES) && !defined(MEDIAINFO_DOLBYE_YES) && !defined(MEDIAINFO_ADM_YES) && !defined(MEDIAINFO_MPEGH3DA_YES)
        (void)Graph;
    #endif
    for (size_t StreamPos=0; StreamPos<(size_t)MI.Count_Get(Stream_Audio); StreamPos++)
    {
        #if defined(MEDIAINFO_AC4_YES)
            if (Graph==Graph_All || Graph==Graph_Ac4)
                Temp+=Ac4_Graph(MI, StreamPos, Level);
        #endif //defined(MEDIAINFO_AC4_YES)
        #if defined(MEDIAINFO_DOLBYE_YES)
            if (Graph==Graph_All || Graph==Graph_Ed2)
                Temp+=Ed2_Graph(MI, StreamPos, Level);
        #endif //defined(MEDIAINFO_DOLBYE_YES)
        #if defined(MEDIAINFO_ADM_YES)
            if (Graph==Graph_All || Graph==Graph_Adm)
                Temp+=Adm_Graph(MI, StreamPos, Level);
        #endif //defined(MEDIAINFO_ADM_YES)
        #if defined(MEDIAINFO_MPEGH3DA_YES)
            if (Graph==Graph_All || Graph==Graph_Mpegh3da)
                Temp+=Mpegh3da_Graph(MI, StreamPos, Level);
        #endif //defined(MEDIAINFO_MPEGH3DA_YES)
    }
    if (!Temp.empty())
        ToReturn+=Temp;
    else
        ToReturn+=NewLine(Level)+"message [shape=plaintext, fontcolor=\"#1565c0\", label=<<b>Graphs are currently available for AC-4, MPEG-H, Dolby ED2, IAB and ADM formats.</b>>]";
    ToReturn+="\n}";

#ifdef MEDIAINFO_GRAPHVIZ_YES
    if (Format==Format_Svg)
        ToReturn=Dot2Svg(ToReturn);
#else //MEDIAINFO_GRAPHVIZ_YES
    (void)Format;
#endif //MEDIAINFO_GRAPHVIZ_YES

    MI.Config.File_ExpandSubs_Set(ExpandSub_Old);

    return Variant(ToReturn).To_Ztring();
}

//***************************************************************************
//
//***************************************************************************

} //NameSpace

#endif
