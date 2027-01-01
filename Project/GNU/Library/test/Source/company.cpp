/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

// Names of companies, models and software, for company.sh
// Usage: mil_company table.csv [output.csv]
// Each line of the table is a small photo created in memory, the first line has the names of the columns: "Exif:" with the name of an Exif tag
// for a text written in the photo, else the field of the General stream with the expected value (empty columns at the end of a line are not
// written, a line starting with "#" is a comment)
// Prints "NOK: message" lines or "OK: count photos", exit code 0 (OK) or 1 (NOK); output.csv: same table with the values of the library

#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include "ZenLib/Ztring.h"
#include "MediaInfo/MediaInfo.h"

typedef std::vector<std::string> line;

static line Split(const std::string& Text)
{
    line Items;
    for (size_t Begin=0;;)
    {
        const size_t End=Text.find(';', Begin);
        Items.push_back(Text.substr(Begin, End==std::string::npos?End:(End-Begin)));
        if (End==std::string::npos)
            return Items;
        Begin=End+1;
    }
}

static std::string Join(line Items)
{
    while (!Items.empty() && Items.back().empty())
        Items.pop_back();
    std::string Text;
    for (size_t i=0; i<Items.size(); i++)
    {
        if (i)
            Text+=';';
        Text+=Items[i];
    }
    return Text;
}

// Little endian number
static std::string Number(size_t Value, size_t Size)
{
    std::string Bytes;
    for (size_t i=0; i<Size; i++)
        Bytes+=(char)((Value>>(i*8))&0xFF);
    return Bytes;
}

// List of tags at the offset Begin of the Exif block, with their texts after it; SubDirectory: list of the Exif tags after these texts, or nothing
static std::string Directory(const std::map<size_t, std::string>& Tags, size_t Begin, const std::map<size_t, std::string>& SubDirectory=std::map<size_t, std::string>())
{
    const size_t Count=Tags.size()+(SubDirectory.empty()?0:1);
    const size_t Texts_Begin=Begin+2+Count*12+4;
    std::string Entries=Number(Count, 2);
    std::string Texts;
    for (const auto& Tag : Tags)
    {
        std::string Text=Tag.second+'\0';
        Entries+=Number(Tag.first, 2)+Number(2, 2)+Number(Text.size(), 4);
        if (Text.size()<=4)
        {
            Text.resize(4);
            Entries+=Text;
            continue;
        }
        Entries+=Number(Texts_Begin+Texts.size(), 4);
        Texts+=Text;
        if (Texts.size()%2)
            Texts+='\0';
    }
    if (!SubDirectory.empty())
    {
        const size_t SubDirectory_Begin=Texts_Begin+Texts.size();
        Entries+=Number(0x8769, 2)+Number(4, 2)+Number(1, 4)+Number(SubDirectory_Begin, 4);
        Texts+=Directory(SubDirectory, SubDirectory_Begin);
    }
    return Entries+Number(0, 4)+Texts;
}

// JPEG of 1 pixel
static std::string Photo(const std::map<std::string, std::string>& Texts)
{
    struct tag
    {
        const char* Name;
        size_t      Id;
        bool        IsExif; // In the list of the Exif tags instead of the main list
    };
    static const tag Names[]=
    {
        { "Make"     , 0x010F, false },
        { "Model"    , 0x0110, false },
        { "Software" , 0x0131, false },
        { "Artist"   , 0x013B, false },
        { "LensMake" , 0xA433, true  },
        { "LensModel", 0xA434, true  },
    };

    std::map<size_t, std::string> Tags, Tags_Exif;
    for (const auto& Name : Names)
    {
        const auto Text=Texts.find(Name.Name);
        if (Text!=Texts.end() && !Text->second.empty())
            (Name.IsExif?Tags_Exif:Tags)[Name.Id]=Text->second;
    }
    const std::string Exif=std::string("Exif\0\0II*\0\x08\0\0\0", 14)+Directory(Tags, 8, Tags_Exif);
    const size_t Size=Exif.size()+2;
    return std::string("\xFF\xD8\xFF\xE1")+(char)(Size>>8)+(char)(Size&0xFF)+Exif
         + std::string("\xFF\xC0\x00\x0B\x08\x00\x01\x00\x01\x01\x01\x11\x00\xFF\xDA\x00\x08\x01\x01\x00\x00\x3F\x00\x00\xFF\xD9", 26);
}

int main(int argc, char* argv[])
{
    if (argc<2 || argc>3)
    {
        fprintf(stderr, "Usage: mil_company table.csv [output.csv]\n");
        return 1;
    }
    std::ifstream Table(argv[1], std::ios::binary);
    std::ofstream Output;
    if (argc==3)
        Output.open(argv[2], std::ios::binary);
    std::string Text;
    if (!std::getline(Table, Text) || (argc==3 && !Output))
    {
        printf("NOK: %s can not be read or %s can not be written\n", argv[1], argc==3?argv[2]:"nothing");
        return 1;
    }
    Output<<Text<<'\n';

    const line Columns=Split(Text);
    const std::string Exif("Exif:");
    size_t Count=0;
    int Status=0;
    for (size_t Line=2; std::getline(Table, Text); Line++)
    {
        if (Text.empty() || Text[0]=='#')
        {
            Output<<Text<<'\n';
            continue;
        }
        line Values=Split(Text);
        if (Values.size()>Columns.size())
        {
            printf("NOK: line %u, too many columns\n", (unsigned)Line);
            Status=1;
            continue;
        }
        Values.resize(Columns.size());

        std::map<std::string, std::string> Texts;
        for (size_t i=0; i<Columns.size(); i++)
            if (!Columns[i].compare(0, Exif.size(), Exif))
                Texts[Columns[i].substr(Exif.size())]=Values[i];
        const std::string File=Photo(Texts);
        MediaInfoLib::MediaInfo MI;
        MI.Open_Buffer_Init(File.size());
        MI.Open_Buffer_Continue((const MediaInfo_int8u*)File.data(), File.size());
        MI.Open_Buffer_Finalize();
        if (MI.Get(MediaInfoLib::Stream_General, 0, __T("Format"))!=__T("JPEG"))
        {
            printf("NOK: line %u, the photo is not read\n", (unsigned)Line);
            return 1;
        }
        Count++;
        for (size_t i=0; i<Columns.size(); i++)
            if (Columns[i].compare(0, Exif.size(), Exif))
            {
                const std::string Value=ZenLib::Ztring(MI.Get(MediaInfoLib::Stream_General, 0, ZenLib::Ztring().From_UTF8(Columns[i]))).To_UTF8();
                if (Value!=Values[i])
                {
                    printf("NOK: line %u, %s is \"%s\" instead of \"%s\"\n", (unsigned)Line, Columns[i].c_str(), Value.c_str(), Values[i].c_str());
                    Status=1;
                    Values[i]=Value;
                }
            }
        Output<<Join(Values)<<'\n';
    }
    if (!Status)
        printf("OK: %u photos\n", (unsigned)Count);

    return Status;
}
