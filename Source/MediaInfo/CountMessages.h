/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

#ifndef MediaInfo_CountMessagesH
#define MediaInfo_CountMessagesH

#include "MediaInfo/CountPlural.h"
#include "MediaInfo/InfoTable.h"

namespace MediaInfoLib
{
namespace CountMessages
{
typedef InfoTranslation Translation;

inline std::string Lookup(const Translation& Catalog, const std::string& Key)
{
    std::string Value;
    Catalog.Get(Key, Value);
    return Value;
}

inline std::string Locale(const Translation& Catalog)
{
    std::string Result=Lookup(Catalog, "  Language_ISO639");
    for (size_t Pos=0; Pos<Result.size(); ++Pos)
    {
        if (Result[Pos]>='A' && Result[Pos]<='Z') Result[Pos]+='a'-'A';
        if (Result[Pos]=='_') Result[Pos]='-';
    }
    // Historical MediaInfo catalog identifiers.
    if (Result=="gr") Result="el";
    if (Result=="pt") Result="pt-PT";
    return Result;
}

// Catalog rules are compiled when the language is loaded, before formatting counts.
struct CatalogRules
{
    CountPlural::Rules Plurals;
    bool HasRules;
    int Legacy[6];

    CatalogRules() : HasRules(false)
    {
        for (size_t Pos=0; Pos<6; ++Pos) Legacy[Pos]=0;
    }

    void Load(const Translation& Catalog)
    {
        *this=CatalogRules();
        if (Lookup(Catalog, "  Config_Text_PluralRules")!="1") return;
        const std::string Prefix="  Config_Text_PluralRule.";
        const std::vector<std::string> Keys=Catalog.Keys(Prefix);
        for (size_t Key=0; Key<Keys.size(); ++Key)
        {
            bool Known=false;
            for (size_t Pos=0; Pos<5; ++Pos)
                if (Keys[Key]==Prefix+CountPlural::Name((CountPlural::Category)Pos)) Known=true;
            if (!Known) return;
        }
        for (size_t Pos=0; Pos<5; ++Pos)
        {
            CountPlural::Category Category=(CountPlural::Category)Pos;
            if (!Plurals.Set(Category, Lookup(Catalog, Prefix+CountPlural::Name(Category)))) return;
        }
        const std::string Mapping=Lookup(Catalog, "  Config_Text_PluralLegacy");
        if (!Mapping.empty())
        {
            unsigned Seen=0;
            for (size_t Start=0;;)
            {
                size_t End=Mapping.find(',', Start);
                const std::string Item=Mapping.substr(Start, End==std::string::npos?End:End-Start);
                const size_t Equal=Item.find('=');
                if (Equal==std::string::npos || Equal+2!=Item.size() || Item[Equal+1]<'0' || Item[Equal+1]>'4') return;
                size_t Category=0;
                while (Category<6 && Item.substr(0, Equal)!=CountPlural::Name((CountPlural::Category)Category)) ++Category;
                if (Category==6 || (Seen&(1U<<Category))) return;
                Seen|=1U<<Category;
                Legacy[Category]=Item[Equal+1]-'0';
                if (End==std::string::npos) break;
                Start=End+1;
            }
            if (!(Seen&(1U<<CountPlural::Other))) return;
            for (size_t Pos=0; Pos<6; ++Pos)
                if (!(Seen&(1U<<Pos))) Legacy[Pos]=Legacy[CountPlural::Other];
        }
        HasRules=true;
    }

    CountPlural::Result Select(const std::string& Locale, const std::string& Count) const
    {
        return HasRules?Plurals.Select(Count):CountPlural::Select(Locale, Count);
    }
};

// Only named arguments are interpreted. Inserted metadata is never parsed again.
// CountOptional: the text may express the count without the number (e.g. Arabic dual).
inline bool Expand(const std::string& Pattern, const std::string& Count, const std::string& Formats, bool WithFormats, std::string& Result, bool CountOptional=false)
{
    Result.clear();
    unsigned Counts=0, FormatLists=0;
    for (size_t Pos=0; Pos<Pattern.size();)
    {
        char C=Pattern[Pos++];
        if (C=='{' || C=='}')
        {
            if (Pos<Pattern.size() && Pattern[Pos]==C)
            {
                Result+=C;
                ++Pos;
            }
            else if (C=='{')
            {
                size_t End=Pattern.find('}', Pos);
                if (End==std::string::npos) return false;
                std::string Name=Pattern.substr(Pos, End-Pos);
                if (Name=="count") { Result+=Count; ++Counts; }
                else if (WithFormats && Name=="formats") { Result+=Formats; ++FormatLists; }
                else return false;
                Pos=End+1;
            }
            else return false;
        }
        else Result+=C;
    }
    return (Counts==1 || (CountOptional && !Counts)) && FormatLists==(WithFormats?1U:0U);
}

inline std::string Number(const std::string& Count, const Translation& Catalog)
{
    std::string Result=Count;
    size_t Dot=Result.find('.');
    if (Dot==std::string::npos) Dot=Result.size();
    else
    {
        std::string Separator=Lookup(Catalog, "  Config_Text_FloatSeparator");
        if (!Separator.empty()) Result.replace(Dot, 1, Separator);
    }
    // Keep the existing number-presentation policy; plural selection precedes it.
    if (Dot>3 && Result[0]=='-') --Dot;
    if (Dot>3)
    {
        std::string Separator=" ";
        Catalog.Get("  Config_Text_ThousandsSeparator", Separator);
        Result.insert(Dot-3, Separator);
    }
    return Result;
}

inline std::string Invariant(const Translation& Catalog, const std::string& Unit)
{
    std::string Text=Lookup(Catalog, Unit);
    if (!Text.empty()) return Text;
    Text=Lookup(Catalog, Unit+'1');
    if (!Text.empty() && Text==Lookup(Catalog, Unit+'2') && Text==Lookup(Catalog, Unit+'3'))
        return Text;
    return std::string();
}

inline int LegacyForm(const std::string& Locale, CountPlural::Category Category)
{
    std::string Base=Locale.substr(0, Locale.find_first_of("-_"));
    if (Base=="cs" || Base=="sk" || Base=="pl" || Base=="ru" || Base=="be" || Base=="uk" || Base=="hr" || Base=="lt" || Base=="ro")
    {
        // These catalogs distinguish one, few and the remaining integer forms.
        if (Category==CountPlural::One) return 1;
        if (Category==CountPlural::Few) return 2;
        // Decimal numbers: 4th form (genitive singular), the few form in Russian.
        if (Base=="cs" || Base=="sk" || Base=="lt")
            return Category==CountPlural::Many?4:3;
        if (Base=="pl" || Base=="be" || Base=="uk")
            return Category==CountPlural::Other?4:3;
        if (Base=="ru")
            return Category==CountPlural::Other?2:3;
        return 3;
    }
    // Other legacy catalogs provide a binary distinction (or invariant forms).
    return Category==CountPlural::One?1:2;
}

// Numbers: catalog of the number separators, if not the one of the text (fallback to the English text)
inline bool Pattern(const Translation& Catalog, const std::string& Key, CountPlural::Category Category,
                    const std::string& Count, const std::string& Formats, bool WithFormats, std::string& Result, const Translation* Numbers=NULL)
{
    std::string Other=Lookup(Catalog, Key+".other");
    if (Other.empty()) return false;
    std::string Text=Lookup(Catalog, Key+'.'+CountPlural::Name(Category));
    // One and two may be expressed by the noun alone (e.g. Arabic singular and dual), not the other categories
    const bool CountOptional=!Text.empty() && (Category==CountPlural::One || Category==CountPlural::Two);
    if (Text.empty()) Text=Other;
    return Expand(Text, Number(Count, Numbers?*Numbers:Catalog), Formats, WithFormats, Result, CountOptional);
}

inline bool Unit(const Translation& Catalog, const CatalogRules& Rules, const std::string& Locale, const std::string& Count,
                 const std::string& Name, bool AlwaysSame, std::string& Result, const Translation* Numbers=NULL)
{
    const Translation& NumberCatalog=Numbers?*Numbers:Catalog;
    CountPlural::Result Plural=Rules.Select(Locale, Count);
    std::string Same=Invariant(Catalog, Name);
    if (!Plural.Valid)
    {
        // Legacy frame-rate expressions are labels, not numbers to evaluate.
        if (Count.empty() || Count.find_first_not_of("0123456789.+-/*() ")!=std::string::npos || Same.empty())
            return false;
        Result=Count+Same;
        return true;
    }
    if (AlwaysSame)
    {
        std::string Text=Lookup(Catalog, Name);
        if (Text.empty()) Text=Same;
        if (Text.empty()) return false;
        Result=Number(Count, NumberCatalog)+Text;
        return true;
    }
    std::string Zero=Lookup(Catalog, Name+'0');
    if (Count=="0" && !Zero.empty())
    {
        Result=Zero;
        return true;
    }
    if (Plural.KnownLocale && Pattern(Catalog, Name, Plural.Value, Count, std::string(), false, Result, Numbers)) return true;
    if (!Same.empty())
    {
        Result=Number(Count, NumberCatalog)+Same;
        return true;
    }
    if (!Plural.KnownLocale) return false;
    int Form=Rules.HasRules?Rules.Legacy[Plural.Value]:LegacyForm(Locale, Plural.Value);
    std::string Text=Form?Lookup(Catalog, Name+char('0'+Form)):std::string();
    const size_t Dot=Count.find('.');
    if (Text.empty() && Dot!=std::string::npos)
    {
        // Catalog without the form of decimal numbers: form of the integer part, as before.
        const CountPlural::Result Integer=Rules.Select(Locale, std::string(Count.substr(0, Dot)));
        Form=Rules.HasRules?Rules.Legacy[Integer.Value]:LegacyForm(Locale, Integer.Value);
        if (Form) Text=Lookup(Catalog, Name+char('0'+Form));
    }
    if (Text.empty()) return false;
    Result=Number(Count, NumberCatalog)+Text;
    return true;
}

inline std::string FormatUnit(const Translation& Selected, const Translation& English,
                         const CatalogRules& SelectedRules, const CatalogRules& EnglishRules, const std::string& Count, const std::string& Name, bool AlwaysSame)
{
    std::string Result;
    if (Unit(Selected, SelectedRules, Locale(Selected), Count, Name, AlwaysSame, Result) ||
        Unit(English, EnglishRules, "en", Count, Name, AlwaysSame, Result, &Selected)) //English text, numbers as in the rest of the output
        return Result;
    // Measures may be literal symbols absent from catalogs (e.g. TiB or cd/m2).
    if (AlwaysSame || (Lookup(Selected, Name+'1').empty() && Lookup(English, Name+'1').empty()))
        return (CountPlural::Select("en", Count).Valid?Number(Count, Selected):Count)+Name;
    return Count;
}

inline std::string Format(const Translation& Selected, const Translation& English,
                     const CatalogRules& SelectedRules, const CatalogRules& EnglishRules, const ZenLib::ZtringListList& Request)
{
    std::string Message, Count, Kind, Formats;
    unsigned Seen=0;
    for (size_t Pos=0; Pos<Request.size(); ++Pos)
    {
        if (Request[Pos].empty() || Request[Pos].size()>2) return std::string();
        const std::string Key=Request[Pos][0].To_UTF8();
        std::string Value=Request[Pos].size()>1?Request[Pos][1].To_UTF8():std::string();
        unsigned Bit=0;
        if (Key=="Message") { Message=Value; Bit=1; }
        else if (Key=="Count") { Count=Value; Bit=2; }
        else if (Key=="Kind") { Kind=Value; Bit=4; }
        else if (Key=="Formats") { Formats=Value; Bit=8; }
        else return std::string();
        if (Seen&Bit) return std::string();
        Seen|=Bit;
    }
    bool IsFile=Message=="FileCount";
    bool WithFormats=Message=="StreamSummary";
    bool More=Message=="StreamSummaryMore";
    if (!IsFile && !WithFormats && !More && Message!="StreamCount") return std::string();
    if (Seen!=(IsFile?3U:WithFormats?15U:7U) || Count.empty() || Count.find_first_not_of("0123456789")!=std::string::npos)
        return std::string();

    std::string Noun;
    if (IsFile) Noun=" file";
    else if (Kind=="Audio") Noun=" audio stream";
    else if (Kind=="Video") Noun=" video stream";
    else if (Kind=="Text") Noun=" text stream";
    else if (Kind=="Image") Noun=" image stream";
    else if (Kind=="Other") Noun=" other stream";
    else if (Kind=="Menu") Noun=" menu stream";
    else return std::string();

    std::string SelectedLocale=Locale(Selected);
    CountPlural::Result Plural=SelectedRules.Select(SelectedLocale, Count);
    std::string Key=Message+(IsFile?std::string():"."+Kind);
    std::string Result;
    if (Plural.KnownLocale && Pattern(Selected, Key, Plural.Value, Count, Formats, WithFormats, Result))
        return Result;

    // Legacy fragments are resolved as a family, without borrowing English suffixes.
    bool Local=Unit(Selected, SelectedRules, SelectedLocale, Count, Noun, false, Result);
    std::string Below=Local?Lookup(Selected, "see below"):std::string();
    if (More && Below.empty()) Local=false;
    if (!Local)
    {
        CountPlural::Result En=EnglishRules.Select("en", Count);
        if (Pattern(English, Key, En.Value, Count, Formats, WithFormats, Result)) return Result;
        if (!Unit(English, EnglishRules, "en", Count, Noun, false, Result))
            Result=Number(Count, English)+Noun+(En.Value==CountPlural::One?std::string():"s");
        Below="see below";
    }
    if (WithFormats || More)
    {
        std::string Key=WithFormats?": ":", ";
        std::string Separator=Local?Lookup(Selected, Key):std::string();
        if (Separator.empty()) Separator=Key;
        Result+=Separator+(WithFormats?Formats:Below);
    }
    return Result;
}
}
}
#endif
