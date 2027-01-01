/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//
// Links:
//
// http://www.fileformat.info/format/jpeg/
// http://park2.wakwak.com/~tsuruzoh/Computer/Digicams/exif-e.html
// http://www.w3.org/Graphics/JPEG/jfif3.pdf
// http://www.sentex.net/~mwandel/jhead/
// https://github.com/corkami/formats/blob/master/image/jpeg.md
//
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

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
#if defined(MEDIAINFO_JPEG_YES) || defined(MEDIAINFO_DCP_YES) || defined(MEDIAINFO_MXF_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Variant.h"
#include <string>
using namespace ZenLib;
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
void Jpeg_AddDec(string& Current, int8u Value)
{
    if (Value < 10)
        Current += '0' + Value;
    else
    {
        Current += '1';
        Current += '0' - 10 + Value;
    }
}

//---------------------------------------------------------------------------
string Jpeg_WithLevel(string Profile, int8u Level, bool HasSubLevel=false)
{
    Profile += '@';
    if (HasSubLevel)
        Profile += 'M'; // Has Mainlevel
    Profile += 'L';
    Jpeg_AddDec(Profile, Level & 0xF);
    if (HasSubLevel)
    {
        Profile += 'S'; // Has Sublevel
        Profile += 'L';
        Jpeg_AddDec(Profile, Level >> 4);
    }
    return Profile;
}

//---------------------------------------------------------------------------
string Jpeg2000_Rsiz(int16u Rsiz)
{
    if (Rsiz&(1<<14))
    {
        string Result="HTJ2K";
        Rsiz^=(1<<14);
        if (Rsiz)
        {
            Result+=" / ";
            Result+=Jpeg2000_Rsiz(Rsiz);
        }
        return Result;
    }

    switch (Rsiz)
    {
        case 0x0000: return "No restrictions";
        case 0x0001: return "Profile-0";
        case 0x0002: return "Profile-1";
        case 0x0003: return "D-Cinema 2k";
        case 0x0004: return "D-Cinema 4k";
        case 0x0005: return "D-Cinema 2k Scalable";
        case 0x0006: return "D-Cinema 4k Scalable";
        case 0x0007: return "Long-term storage";
        case 0x0306: return "BCMR@L6"; //Broadcast Contribution Multi-tile Reversible
        case 0x0307: return "BCMR@L7"; //Broadcast Contribution Multi-tile Reversible
        default:
            switch ((Rsiz & 0xFFF0))
            {
                case 0x0100: return Jpeg_WithLevel("BCS", (int8u)Rsiz); //Broadcast Contribution Single-tile 
                case 0x0200: return Jpeg_WithLevel("BCM", (int8u)Rsiz); //Broadcast Contribution Multi-tile
                default:;
            }
            switch ((Rsiz & 0xFF00))
            {
                case 0x0400: return Jpeg_WithLevel("IMFS2k", (int8u)Rsiz, true); // IMF Single-tile 2k
                case 0x0500: return Jpeg_WithLevel("IMFS4k", (int8u)Rsiz, true); // IMF Single-tile 4k
                case 0x0600: return Jpeg_WithLevel("IMFS8k", (int8u)Rsiz, true); // IMF Single-tile 8k
                case 0x0700: return Jpeg_WithLevel("IMFMR2k", (int8u)Rsiz, true); // IMF Single/Multi-tile 2k
                case 0x0800: return Jpeg_WithLevel("IMFMR4k", (int8u)Rsiz, true); // IMF Single/Multi-tile 4k
                case 0x0900: return Jpeg_WithLevel("IMFMR8k", (int8u)Rsiz, true); // IMF Single/Multi-tile 8k
                default:;
            }
            return To_Text(Rsiz, 16);
    }
}

} //NameSpace

//---------------------------------------------------------------------------
#endif //...
//---------------------------------------------------------------------------

//***************************************************************************
//
//***************************************************************************

//---------------------------------------------------------------------------
#if defined(MEDIAINFO_JPEG_YES)
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
#include "MediaInfo/Image/File_Jpeg.h"
#include "MediaInfo/File__MultipleParsing.h"
#include "MediaInfo/Image/File_GainMap.h"
#if defined(MEDIAINFO_PSD_YES)
    #include "MediaInfo/Image/File_Psd.h"
#endif
#if defined(MEDIAINFO_C2PA_YES)
    #include "MediaInfo/Tag/File_C2pa.h"
#endif
#if defined(MEDIAINFO_EXIF_YES)
    #include "MediaInfo/Tag/File_Exif.h"
#endif
#if defined(MEDIAINFO_ICC_YES)
    #include "MediaInfo/Tag/File_Icc.h"
#endif
#if defined(MEDIAINFO_XMP_YES)
    #include "MediaInfo/Tag/File_Xmp.h"
#endif
#if defined(MEDIAINFO_MPEG4_YES)
    #include "MediaInfo/Multiple/File_Mpeg4.h"
#endif
#include "MediaInfo/MediaInfo_Config_MediaInfo.h"
#include "ThirdParty/fmt/format.h"
#include "ZenLib/Utils.h"
#include <algorithm>
#include <map>
#include <tuple>
#include <vector>
using namespace ZenLib;
using namespace std;
//---------------------------------------------------------------------------

namespace MediaInfoLib
{

//***************************************************************************
// Constants
//***************************************************************************

//---------------------------------------------------------------------------
namespace Elements
{
    const int16u TEM =0xFF01;
    const int16u RE30=0xFF30; //JPEG 2000
    const int16u RE31=0xFF31; //JPEG 2000
    const int16u RE32=0xFF32; //JPEG 2000
    const int16u RE33=0xFF33; //JPEG 2000
    const int16u RE34=0xFF34; //JPEG 2000
    const int16u RE35=0xFF35; //JPEG 2000
    const int16u RE36=0xFF36; //JPEG 2000
    const int16u RE37=0xFF37; //JPEG 2000
    const int16u RE38=0xFF38; //JPEG 2000
    const int16u RE39=0xFF39; //JPEG 2000
    const int16u RE3A=0xFF3A; //JPEG 2000
    const int16u RE3B=0xFF3B; //JPEG 2000
    const int16u RE3C=0xFF3C; //JPEG 2000
    const int16u RE3D=0xFF3D; //JPEG 2000
    const int16u RE3E=0xFF3E; //JPEG 2000
    const int16u RE3F=0xFF3F; //JPEG 2000
    const int16u RE44=0xFF44; //JPEG 2000 Found with Kakadu
    const int16u SOC =0xFF4F; //JPEG 2000
    const int16u CAP =0xFF50; //JPEG 2000
    const int16u SIZ =0xFF51; //JPEG 2000
    const int16u COD =0xFF52; //JPEG 2000
    const int16u COC =0xFF53; //JPEG 2000
    const int16u TLM =0xFF55; //JPEG 2000
    const int16u PLM =0xFF57; //JPEG 2000
    const int16u PLT =0xFF58; //JPEG 2000
    const int16u CPF =0xFF59; //JPEG 2000 HT
    const int16u QCD =0xFF5C; //JPEG 2000
    const int16u QCC =0xFF5D; //JPEG 2000
    const int16u RGN =0xFF5E; //JPEG 2000
    const int16u POC =0xFF5F; //JPEG 2000
    const int16u PPM =0xFF60; //JPEG 2000
    const int16u PPT =0xFF61; //JPEG 2000
    const int16u CRG =0xFF63; //JPEG 2000
    const int16u CME =0xFF64; //JPEG 2000
    const int16u SEC =0xFF65; //JPEG 2000 Secure
    const int16u EPB =0xFF66; //JPEG 2000 Wireless
    const int16u ESD =0xFF67; //JPEG 2000 Wireless
    const int16u EPC =0xFF68; //JPEG 2000 Wireless
    const int16u RED =0xFF69; //JPEG 2000 Wireless
    const int16u SOT =0xFF90; //JPEG 2000
    const int16u SOP =0xFF91; //JPEG 2000
    const int16u EPH =0xFF92; //JPEG 2000
    const int16u SOD =0xFF93; //JPEG 2000
    const int16u ISEC=0xFF94; //JPEG 2000 Secure
    const int16u SOF0=0xFFC0;
    const int16u SOF1=0xFFC1;
    const int16u SOF2=0xFFC2;
    const int16u SOF3=0xFFC3;
    const int16u DHT =0xFFC4;
    const int16u SOF5=0xFFC5;
    const int16u SOF6=0xFFC6;
    const int16u SOF7=0xFFC7;
    const int16u JPG =0xFFC8;
    const int16u SOF9=0xFFC9;
    const int16u SOFA=0xFFCA;
    const int16u SOFB=0xFFCB;
    const int16u DAC =0xFFCC;
    const int16u SOFD=0xFFCD;
    const int16u SOFE=0xFFCE;
    const int16u SOFF=0xFFCF;
    const int16u RST0=0xFFD0;
    const int16u RST1=0xFFD1;
    const int16u RST2=0xFFD2;
    const int16u RST3=0xFFD3;
    const int16u RST4=0xFFD4;
    const int16u RST5=0xFFD5;
    const int16u RST6=0xFFD6;
    const int16u RST7=0xFFD7;
    const int16u SOI =0xFFD8;
    const int16u EOI =0xFFD9; //EOC in JPEG 2000
    const int16u SOS =0xFFDA;
    const int16u DQT =0xFFDB;
    const int16u DNL =0xFFDC;
    const int16u DRI =0xFFDD;
    const int16u DHP =0xFFDE;
    const int16u EXP =0xFFDF;
    const int16u APP0=0xFFE0;
    const int16u APP1=0xFFE1;
    const int16u APP2=0xFFE2;
    const int16u APP3=0xFFE3;
    const int16u APP4=0xFFE4;
    const int16u APP5=0xFFE5;
    const int16u APP6=0xFFE6;
    const int16u APP7=0xFFE7;
    const int16u APP8=0xFFE8;
    const int16u APP9=0xFFE9;
    const int16u APPA=0xFFEA;
    const int16u APPB=0xFFEB;
    const int16u APPC=0xFFEC;
    const int16u APPD=0xFFED;
    const int16u APPE=0xFFEE;
    const int16u APPF=0xFFEF;
    const int16u JPG0=0xFFF0;
    const int16u JPG1=0xFFF1;
    const int16u JPG2=0xFFF2;
    const int16u JPG3=0xFFF3;
    const int16u JPG4=0xFFF4;
    const int16u JPG5=0xFFF5;
    const int16u JPG6=0xFFF6;
    const int16u JPG7=0xFFF7;
    const int16u JPG8=0xFFF8;
    const int16u JPG9=0xFFF9;
    const int16u JPGA=0xFFFA;
    const int16u JPGB=0xFFFB;
    const int16u JPGC=0xFFFC;
    const int16u JPGD=0xFFFD;
    const int16u COM =0xFFFE;
}

//---------------------------------------------------------------------------
// Borland C++ does not accept local template
struct Jpeg_samplingfactor
{
    int8u Ci;
    int8u Hi;
    int8u Vi;
};

//***************************************************************************
// JPEG 2000 coding passes
//***************************************************************************

//---------------------------------------------------------------------------
// Reversible transformation: is there at least one code-block without all its coding passes?
// Only the packet headers (ISO/IEC 15444-1 B.10, ISO/IEC 15444-15 for HT) are parsed, when they are received
class jp2k_passes
{
public :
    enum result
    {
        Result_Unknown, //No missing coding pass found, or not supported
        Result_NeedMoreData,
        Result_Lossy,
        Result_Invalid, //Not coherent
    };

    //Marker segment of the main header and of the header of the first tile-part
    void Segment(int16u Code, const int8u* Data, size_t Size);

    //Data after the SOD marker of the first tile-part
    //If more data is needed, Parsed is the count of bytes not needed anymore and the next call is with the bytes after them
    result Parse(const int8u* Data, size_t Size, size_t& Parsed);

private :
    //Protection against huge counts of elements in small contents
    static const size_t Precincts_Max=1<<16; //Per tile
    static const size_t Precincts_Total_Max=1<<18; //In the tiles being parsed
    static const int64u Work_Max=1<<22;

    struct style
    {
        int8u Levels;
        int8u Width;
        int8u Height;
        int8u Style;
        int8u Transformation;
        vector<int8u> Precincts;
    };
    struct progression
    {
        int8u  Resolution_Begin;
        int8u  Resolution_End;
        int16u Component_Begin;
        int16u Component_End;
        int16u Layer_End;
        int8u  Order;
    };
    struct params
    {
        bool HasCOD=false;
        int8u Progression=0;
        int16u Layers=0;
        style COD;
        map<int16u, style> COC;
        vector<int8u> QCD;
        map<int16u, vector<int8u> > QCC;
        map<int16u, int8u> RGN;
        vector<progression> POC;
    };
    struct component
    {
        int8u X;
        int8u Y;
    };

    struct bits
    {
        const int8u* Data;
        size_t Size;
        size_t Pos;
        int8u Current=0;
        int8u Remaining=0;
        bool IsTruncated=false;

        bits(const int8u* Data_, size_t Size_, size_t Pos_)
            : Data(Data_)
            , Size(Size_)
            , Pos(Pos_)
        {
        }

        bool Get1()
        {
            if (!Remaining)
            {
                if (Pos>=Size)
                {
                    IsTruncated=true;
                    return false;
                }
                Remaining=Current==0xFF?7:8; //Bit stuffing
                Current=Data[Pos++];
            }
            Remaining--;
            return (Current>>Remaining)&1;
        }

        int64u Get(int32u Count)
        {
            int64u Value=0;
            for (; Count; Count--)
                Value=(Value<<1)|(int64u)Get1();
            return Value;
        }

        void Align()
        {
            if (Current==0xFF)
                Pos++;
        }
    };

    struct tagtree
    {
        struct node
        {
            int32u Value=0;
            bool IsKnown=false;
        };
        struct level
        {
            size_t Width;
            size_t Offset;
        };
        vector<level> Levels;
        vector<node> Nodes;

        void Init(size_t Width, size_t Height)
        {
            size_t Offset=0;
            for (;;)
            {
                Levels.push_back({Width, Offset});
                Offset+=Width*Height;
                if (Width*Height<=1)
                    break;
                Width=(Width+1)/2;
                Height=(Height+1)/2;
            }
            Nodes.resize(Offset);
        }

        //Is the value less than the threshold?
        bool Parse(bits& BS, size_t X, size_t Y, int32u Threshold)
        {
            int32u Low=0;
            bool IsKnown=false;
            for (size_t i=Levels.size(); i; i--)
            {
                auto& Node=Nodes[Levels[i-1].Offset+(Y>>(i-1))*Levels[i-1].Width+(X>>(i-1))];
                if (Node.Value<Low)
                    Node.Value=Low;
                while (!Node.IsKnown && Node.Value<Threshold)
                {
                    if (BS.Get1())
                        Node.IsKnown=true;
                    else
                        Node.Value++;
                }
                Low=Node.Value;
                IsKnown=Node.IsKnown;
            }
            return IsKnown && Low<Threshold;
        }
    };

    enum kind : int8u
    {
        Kind_Part1, //ISO/IEC 15444-1 block coder
        Kind_HT_Placeholders, //HT, no HT cleanup pass yet
        Kind_HT,
    };
    struct block
    {
        int32u Passes=0; //0 if not yet included
        int32u Cleanup=0; //HT: 1 + index of the last HT cleanup pass with data
        int16u ZeroPlanes=0;
        int8u LengthBits=3;
        kind Kind=Kind_Part1;
    };
    struct band
    {
        size_t Width;
        size_t Height;
        int16u Planes;
        tagtree Inclusion;
        tagtree ZeroPlanes;
        vector<block> Blocks;
    };
    struct resolution //Of a tile-component
    {
        int16u Component;
        int8u Number;
        int8u Style;
        int8u Width; //Code-blocks, exponent
        int8u Height;
        int8u P_Width; //Precincts, exponent
        int8u P_Height;
        int16u Planes[3]; //Per sub-band
        int64u Scale;
        int64u C_X0, C_Y0, C_X1, C_Y1; //Tile-component
        int64u P_X0, P_Y0, P_X1; //Precincts
        size_t Precincts_Begin; //In the list of precincts
    };
    struct precinct
    {
        int32u Resolution; //In the list of resolutions
        int32u X;
        int32u Y;
        int16u Layer; //Next one
        vector<band> Bands; //Only if there are packets before and after
    };
    struct tile : params
    {
        //Packet headers in PPM or PPT marker segments
        bool HasPPT=false;
        bool HasHeaders=false;
        vector<int8u> Headers; //Received and not yet parsed
        size_t Headers_Pos=0;
        map<int8u, vector<int8u> > PPT; //Of the current tile-part header
        int64u Headers_Size=0; //All tile-parts, with the data if the packet headers are in it

        //Packets
        bool IsStarted=false;
        vector<resolution> Resolutions;
        vector<precinct> Precincts;
        size_t Precincts_Remaining=0; //With a next layer
        int64u Body_Size=0; //Remaining bytes in the body of the last packet
        size_t Needed_Size=0; //For trying again to parse a packet header not complete
        vector<int8u> Remaining; //Bytes not parsed in the previous tile-part

        //Position in the progression
        progression Volume;
        size_t Volumes_Count=0;
        vector<int32u> Order; //Precincts in the volume, in the order of the packets
        size_t First=0; //Precincts sharing the loop on layers
        size_t Last=0;
        size_t Current=0;
        int16u Layer=0;
        int16u Layer_End=0;
    };
    enum step : int8u
    {
        Step_Begin,
        Step_TilePart, //Or end of the codestream
        Step_Header,
        Step_Data,
    };

    static int64u CeilDiv(int64u Value, int64u Divisor)
    {
        return (Value+Divisor-1)/Divisor;
    }
    static int32u Log2(int32u Value)
    {
        int32u Result=0;
        while (Value>>=1)
            Result++;
        return Result;
    }
    bool Invalid()
    {
        IsInvalid=true;
        return false;
    }

    void Segment_SIZ(const int8u* Data, size_t Size);
    bool Segment_Style(const int8u* Data, size_t Size, bool HasPrecincts, style& Style);
    void Segment_POC(const int8u* Data, size_t Size, vector<progression>& POC);
    void Segment_Params(int16u Code, const int8u* Data, size_t Size, params& Params);
    void Segment_Tile(int16u Code, const int8u* Data, size_t Size, tile& Tile);
    void TilePart_Begin(const int8u* Data);
    void TilePart_Header_End();
    size_t TilePart_Data(const int8u* Data, size_t Size, bool IsEnd);
    result Parse_End();
    const params& Tile_Params(const tile& Tile) {return Tile.HasCOD?(const params&)Tile:Main;}
    const vector<progression>& Tile_POC(const tile& Tile) {return Tile.POC.empty()?Main.POC:Tile.POC;}
    bool Tile_Precincts(tile& Tile);
    size_t Tile_Packets(tile& Tile, const int8u* Data, size_t Size, bool IsEnd);
    precinct* Tile_Precinct(tile& Tile);
    void Precinct_Begin(const tile& Tile, precinct& Precinct);
    void Precinct_End(precinct& Precinct);
    bool Parse_Packet(precinct& Precinct, int8u Style, bits& BS, int64u& Length);
    bool IsStopped() {return IsInvalid || !IsSupported || Work>Work_Max;} //Only the structure of the codestream is still parsed

    bool IsSupported=true;
    bool IsInvalid=false;
    bool IsLossy=false;
    step Step=Step_Begin;
    int64u Work=0;
    int64u X0=0, Y0=0, X1=0, Y1=0; //Image
    int64u TileX0=0, TileY0=0, TileWidth=0, TileHeight=0;
    vector<component> Components;
    params Main;
    map<int8u, vector<int8u> > PPM;
    bool HasPPM=false;
    vector<int8u> PPM_Headers;
    size_t PPM_Pos=0;
    map<int16u, tile> Tiles; //Being parsed
    map<int16u, bool> Tiles_Finished; //True if all the packets are parsed
    size_t Precincts_Total=0;
    size_t TilePart_First_HeaderSize=0;
    int16u TilePart_Tile=0;
    int64u TilePart_Size=0; //Remaining bytes
    bool TilePart_IsUpToEnd=false; //Of the codestream
};

//---------------------------------------------------------------------------
void jp2k_passes::Segment(int16u Code, const int8u* Data, size_t Size)
{
    switch (Code)
    {
        case Elements::SIZ :
                            Segment_SIZ(Data, Size);
                            break;
        case Elements::SOT :
                            if (Size!=8)
                            {
                                Invalid();
                                break;
                            }
                            TilePart_Begin(Data);
                            TilePart_First_HeaderSize=12+2; //With the SOD marker
                            break;
        default            :
                            if (TilePart_First_HeaderSize)
                            {
                                TilePart_First_HeaderSize+=4+Size;
                                Segment_Tile(Code, Data, Size, Tiles[TilePart_Tile]);
                            }
                            else if (Code==Elements::PPM)
                            {
                                if (!Size || PPM.find(Data[0])!=PPM.end())
                                {
                                    Invalid();
                                    break;
                                }
                                PPM[Data[0]].assign(Data+1, Data+Size);
                            }
                            else
                                Segment_Params(Code, Data, Size, Main);
    }
}

//---------------------------------------------------------------------------
void jp2k_passes::Segment_SIZ(const int8u* Data, size_t Size)
{
    if (Size<36)
    {
        Invalid();
        return;
    }
    size_t Count=BigEndian2int16u(Data+34);
    X1=BigEndian2int32u(Data+2);
    Y1=BigEndian2int32u(Data+6);
    X0=BigEndian2int32u(Data+10);
    Y0=BigEndian2int32u(Data+14);
    TileWidth=BigEndian2int32u(Data+18);
    TileHeight=BigEndian2int32u(Data+22);
    TileX0=BigEndian2int32u(Data+26);
    TileY0=BigEndian2int32u(Data+30);
    if (Data[0]&0x80) //Extensions of ISO/IEC 15444-2
    {
        IsSupported=false;
        return;
    }
    if (!Count || Size<36+3*Count
     || X0>=X1 || Y0>=Y1
     || TileX0>X0 || TileY0>Y0
     || TileX0+TileWidth<=X0 || TileY0+TileHeight<=Y0)
    {
        Invalid();
        return;
    }
    for (size_t i=0; i<Count; i++)
    {
        component Component;
        Component.X=Data[36+3*i+1];
        Component.Y=Data[36+3*i+2];
        if (!Component.X || !Component.Y)
        {
            Invalid();
            return;
        }
        Components.push_back(Component);
    }
}

//---------------------------------------------------------------------------
bool jp2k_passes::Segment_Style(const int8u* Data, size_t Size, bool HasPrecincts, style& Style)
{
    if (Size<5)
        return Invalid();
    Style.Levels=Data[0];
    Style.Width=(Data[1]&0xF)+2;
    Style.Height=(Data[2]&0xF)+2;
    Style.Style=Data[3];
    Style.Transformation=Data[4];
    if (Style.Transformation>1) //Wavelet transformations of ISO/IEC 15444-2
    {
        IsSupported=false;
        return false;
    }
    if (Style.Levels>32
     || Style.Width+Style.Height>12
     || (Style.Style&0xC0)==0x80) //Mixed without HT
        return Invalid();
    Style.Precincts.clear();
    if (HasPrecincts)
    {
        if (Size<(size_t)6+Style.Levels)
            return Invalid();
        Style.Precincts.assign(Data+5, Data+6+Style.Levels);
    }
    return true;
}

//---------------------------------------------------------------------------
void jp2k_passes::Segment_POC(const int8u* Data, size_t Size, vector<progression>& POC)
{
    size_t Component_Size=Components.size()<257?1:2;
    size_t Entry_Size=5+2*Component_Size;
    if (!Size || Size%Entry_Size)
    {
        Invalid();
        return;
    }
    for (; Size; Data+=Entry_Size, Size-=Entry_Size)
    {
        progression Progression;
        Progression.Resolution_Begin=Data[0];
        Progression.Component_Begin=Component_Size==1?Data[1]:BigEndian2int16u(Data+1);
        Progression.Layer_End=BigEndian2int16u(Data+1+Component_Size);
        Progression.Resolution_End=Data[3+Component_Size];
        Progression.Component_End=Component_Size==1?Data[4+Component_Size]:BigEndian2int16u(Data+4+Component_Size);
        Progression.Order=Data[4+2*Component_Size];
        if (!Progression.Component_End)
            Progression.Component_End=Component_Size==1?256:16384;
        if (Progression.Resolution_Begin>=Progression.Resolution_End || Progression.Resolution_End>33
         || Progression.Component_Begin>=Progression.Component_End
         || !Progression.Layer_End
         || Progression.Order>4)
        {
            Invalid();
            return;
        }
        POC.push_back(Progression);
    }
}

//---------------------------------------------------------------------------
void jp2k_passes::Segment_Params(int16u Code, const int8u* Data, size_t Size, params& Params)
{
    int16u Component=0;
    if (Code==Elements::COC || Code==Elements::QCC || Code==Elements::RGN)
    {
        size_t Component_Size=Components.size()<257?1:2;
        if (Size<=Component_Size)
        {
            Invalid();
            return;
        }
        Component=Component_Size==1?*Data:BigEndian2int16u(Data);
        if (Component>=Components.size())
        {
            Invalid();
            return;
        }
        Data+=Component_Size;
        Size-=Component_Size;
    }
    switch (Code)
    {
        case Elements::COD :
                            if (Size<5 || !Segment_Style(Data+5, Size-5, Data[0]&1, Params.COD))
                            {
                                if (Size<5)
                                    Invalid();
                                break;
                            }
                            Params.HasCOD=true;
                            Params.Progression=Data[1];
                            Params.Layers=BigEndian2int16u(Data+2);
                            if (Params.Progression>4 || !Params.Layers)
                                Invalid();
                            break;
        case Elements::COC :
                            Segment_Style(Data+1, Size-1, Data[0]&1, Params.COC[Component]);
                            break;
        case Elements::QCD :
                            Params.QCD.assign(Data, Data+Size);
                            break;
        case Elements::QCC :
                            Params.QCC[Component].assign(Data, Data+Size);
                            break;
        case Elements::RGN :
                            if (Size!=2 || Data[0]) //Only the implicit ROI (maximum shift) is defined
                            {
                                Invalid();
                                break;
                            }
                            Params.RGN[Component]=Data[1]; //Bit-planes are shifted
                            break;
        case Elements::POC :
                            Segment_POC(Data, Size, Params.POC);
                            break;
        case Elements::PPM : //Is only in the main header
        case Elements::PPT : //Is not in the main header
                            Invalid();
                            break;
        default            : ;
    }
}

//---------------------------------------------------------------------------
void jp2k_passes::Segment_Tile(int16u Code, const int8u* Data, size_t Size, tile& Tile)
{
    if (Code==Elements::PPT)
    {
        if (!Size)
        {
            Invalid();
            return;
        }
        if (Tile.PPT.find(Data[0])!=Tile.PPT.end())
        {
            Invalid();
            return;
        }
        Tile.HasPPT=true;
        Tile.HasHeaders=true;
        Tile.PPT[Data[0]].assign(Data+1, Data+Size);
    }
    else if (!Tile.IsStarted)
        Segment_Params(Code, Data, Size, Tile);
    else if (Code==Elements::POC && !Tile.POC.empty()) //Next progression volumes
        Segment_POC(Data, Size, Tile.POC);
    else
    {
        params Params; //Only in the header of the first tile-part of the tile, not used
        Segment_Params(Code, Data, Size, Params);
    }
}

//---------------------------------------------------------------------------
// Content of the SOT marker segment
void jp2k_passes::TilePart_Begin(const int8u* Data)
{
    TilePart_Tile=BigEndian2int16u(Data);
    TilePart_Size=BigEndian2int32u(Data+2);
    TilePart_IsUpToEnd=!TilePart_Size;
    if (TilePart_IsUpToEnd)
        TilePart_Size=(int64u)-1;
}

//---------------------------------------------------------------------------
void jp2k_passes::TilePart_Header_End()
{
    if (IsStopped())
        return;
    auto& Tile=Tiles[TilePart_Tile];

    //Packet headers of the tile-part, in the order of the PPT marker segments
    if (Tile.Headers_Pos==Tile.Headers.size())
    {
        Tile.Headers.clear();
        Tile.Headers_Pos=0;
    }
    auto Headers_Size=Tile.Headers.size();
    for (const auto& Item : Tile.PPT)
        Tile.Headers.insert(Tile.Headers.end(), Item.second.begin(), Item.second.end());
    Tile.PPT.clear();

    //Packet headers in the main header, for each tile-part in the order of the codestream
    if (HasPPM)
    {
        if (PPM_Headers.size()-PPM_Pos<4 || Tile.HasPPT)
        {
            Invalid();
            return;
        }
        size_t Count=BigEndian2int32u(PPM_Headers.data()+PPM_Pos);
        PPM_Pos+=4;
        if (Count>PPM_Headers.size()-PPM_Pos)
        {
            Invalid();
            return;
        }
        Tile.HasHeaders=true;
        Tile.Headers.insert(Tile.Headers.end(), PPM_Headers.begin()+PPM_Pos, PPM_Headers.begin()+PPM_Pos+Count);
        PPM_Pos+=Count;
    }
    Tile.Headers_Size+=Tile.Headers.size()-Headers_Size;

    //Tile
    auto Finished=Tiles_Finished.find(TilePart_Tile);
    if (Finished!=Tiles_Finished.end())
    {
        if (Finished->second && !Tile.Headers.empty())
            Invalid();
        Tiles.erase(TilePart_Tile);
        return;
    }
    if (Tile.IsStarted)
        return;
    Tile.IsStarted=true;
    if (!Tile_Params(Tile).HasCOD)
    {
        Invalid();
        return;
    }
    if (!Tile_Precincts(Tile))
    {
        Tiles_Finished[TilePart_Tile]=false;
        Tiles.erase(TilePart_Tile);
        return;
    }
    Tile.Precincts_Remaining=Tile.Precincts.size();
    Precincts_Total+=Tile.Precincts.size();
}

//---------------------------------------------------------------------------
// Return the count of bytes not needed anymore
size_t jp2k_passes::TilePart_Data(const int8u* Data, size_t Size, bool IsEnd)
{
    if (IsStopped())
    {
        Tiles.clear();
        return Size;
    }
    auto Item=Tiles.find(TilePart_Tile);
    if (Item==Tiles.end())
    {
        if (Size && Tiles_Finished[TilePart_Tile])
            Invalid(); //Data after the last packet
        return Size;
    }
    auto& Tile=Item->second;

    //Packets, with the bytes not parsed in the previous tile-part
    vector<int8u> Merged;
    auto Before=Tile.Remaining.size();
    if (Before)
    {
        if (Before+Size<Tile.Needed_Size || (Tile.HasHeaders && Tile.Headers_Pos==Tile.Headers.size()))
        {
            if (!IsEnd)
                return 0;
            Tile.Remaining.insert(Tile.Remaining.end(), Data, Data+Size);
            if (!Tile.HasHeaders)
                Tile.Headers_Size+=Size;
            return Size;
        }
        Merged.reserve(Before+Size);
        Merged.assign(Tile.Remaining.begin(), Tile.Remaining.end());
        Merged.insert(Merged.end(), Data, Data+Size);
        Data=Merged.data();
    }
    else if (IsEnd)
        Tile.Needed_Size=0; //A packet is expected to be in a single tile-part
    auto Pos=Tile_Packets(Tile, Data, Before+Size, IsEnd);
    if (Pos==Before+Size && !Tile.Precincts_Remaining && !Tile.Body_Size)
    {
        if (Tile.Headers_Pos!=Tile.Headers.size())
            Invalid();
        Precincts_Total-=Tile.Precincts.size();
        Tiles_Finished[TilePart_Tile]=true;
        Tiles.erase(Item);
        return Size;
    }

    //Bytes not parsed
    if (IsEnd)
    {
        Tile.Remaining.assign(Data+Pos, Data+Before+Size);
        Pos=Before+Size;
    }
    else
        Tile.Remaining.erase(Tile.Remaining.begin(), Tile.Remaining.begin()+min(Pos, Before));
    Pos=Pos>Before?(Pos-Before):0;
    if (!Tile.HasHeaders)
        Tile.Headers_Size+=Pos;
    return Pos;
}

//---------------------------------------------------------------------------
jp2k_passes::result jp2k_passes::Parse(const int8u* Data, size_t Size, size_t& Parsed)
{
    Parsed=0;
    for (;;)
    {
        auto Current=Data+Parsed;
        auto Current_Size=Size-Parsed;
        switch (Step)
        {
            case Step_Begin : //Header of the first tile-part, already parsed
                {
                if (IsInvalid)
                    return Result_Invalid;
                if (!IsSupported || !TilePart_First_HeaderSize)
                    return Result_Unknown;
                if (Components.empty() || TilePart_Size<TilePart_First_HeaderSize)
                    return Result_Invalid;
                TilePart_Size-=TilePart_First_HeaderSize;
                HasPPM=!PPM.empty();
                for (const auto& Item : PPM)
                    PPM_Headers.insert(PPM_Headers.end(), Item.second.begin(), Item.second.end());
                PPM.clear();
                TilePart_Header_End();
                Step=Step_Data;
                }
                break;
            case Step_TilePart :
                {
                if (Current_Size<2)
                    return Result_NeedMoreData;
                auto Code=BigEndian2int16u(Current);
                if (Code==Elements::EOI) //Same value as the EOC marker
                    return Parse_End();
                if (Code!=Elements::SOT)
                    return Result_Invalid;
                if (Current_Size<14)
                    return Result_NeedMoreData;
                TilePart_Begin(Current+4);
                if (BigEndian2int16u(Current+2)!=10 || TilePart_Size<14)
                    return Result_Invalid;
                TilePart_Size-=12;
                Parsed+=12;
                Step=Step_Header;
                }
                break;
            case Step_Header :
                {
                if (TilePart_Size>=2 && Current_Size<2)
                    return Result_NeedMoreData;
                if (TilePart_Size>=2 && BigEndian2int16u(Current)==Elements::SOD)
                {
                    TilePart_Size-=2;
                    Parsed+=2;
                    TilePart_Header_End();
                    Step=Step_Data;
                    break;
                }
                if (TilePart_Size>=4 && Current_Size<4)
                    return Result_NeedMoreData;
                size_t Segment_Size=TilePart_Size>=4?BigEndian2int16u(Current+2):0;
                if (Segment_Size<2 || Segment_Size>TilePart_Size-2)
                {
                    Invalid();
                    Step=Step_Data;
                    break;
                }
                if (Current_Size<2+Segment_Size)
                    return Result_NeedMoreData;
                Segment_Tile(BigEndian2int16u(Current), Current+4, Segment_Size-2, Tiles[TilePart_Tile]);
                TilePart_Size-=2+Segment_Size;
                Parsed+=2+Segment_Size;
                }
                break;
            case Step_Data :
                {
                auto IsEnd=true;
                if (TilePart_IsUpToEnd)
                {
                    //Up to the EOC marker, which can not be in packets
                    auto End=Current;
                    for (;;)
                    {
                        auto Marker=(const int8u*)memchr(End, 0xFF, Current_Size-(End-Current));
                        IsEnd=Marker && Marker+1!=Current+Current_Size;
                        End=Marker?Marker:(Current+Current_Size);
                        if (!IsEnd || End[1]==0xD9)
                            break;
                        End++;
                    }
                    Current_Size=End-Current;
                }
                else if (Current_Size<TilePart_Size)
                    IsEnd=false;
                else
                    Current_Size=(size_t)TilePart_Size;
                Current_Size=TilePart_Data(Current, Current_Size, IsEnd);
                TilePart_Size-=Current_Size;
                Parsed+=Current_Size;
                if (!IsEnd)
                    return Result_NeedMoreData;
                Step=Step_TilePart;
                }
        }
    }
}

//---------------------------------------------------------------------------
// End of the codestream
jp2k_passes::result jp2k_passes::Parse_End()
{
    if (!IsStopped() && HasPPM && PPM_Pos!=PPM_Headers.size())
        Invalid();
    for (auto& Item : Tiles)
    {
        if (IsStopped())
            break;
        auto& Tile=Item.second;
        if (Tile.Precincts.size()>Tile.Headers_Size/Tile_Params(Tile).Layers)
            continue; //Each packet has at least 1 byte of header

        //Last packets, all are present except in the last progression volume
        Tile.Needed_Size=0;
        vector<int8u> Remaining;
        Remaining.swap(Tile.Remaining);
        if (Tile_Packets(Tile, Remaining.data(), Remaining.size(), true)!=Remaining.size()
         || Tile.Body_Size || Tile.Headers_Pos!=Tile.Headers.size()
         || (Tile_POC(Tile).empty() && Tile_Precinct(Tile)))
        {
            if (!IsStopped())
                Invalid();
            break;
        }
        for (auto& Precinct : Tile.Precincts)
            Precinct_End(Precinct);
    }
    if (IsInvalid)
        return Result_Invalid;
    return IsSupported && IsLossy?Result_Lossy:Result_Unknown;
}

//---------------------------------------------------------------------------
// Return the count of bytes not needed anymore
size_t jp2k_passes::Tile_Packets(tile& Tile, const int8u* Data, size_t Size, bool IsEnd)
{
    size_t Pos=0;
    for (;;)
    {
        //Body of the last packet
        if (Tile.Body_Size>Size-Pos)
        {
            Tile.Body_Size-=Size-Pos;
            return Size;
        }
        Pos+=(size_t)Tile.Body_Size;
        Tile.Body_Size=0;

        //Next packet
        auto Precinct=Tile_Precinct(Tile);
        if (IsStopped())
            return Size;
        if (!Precinct)
        {
            if (Pos<Size)
                Invalid(); //Data after the last packet
            return Size;
        }
        auto Begin=Pos;
        if (Size-Pos<Tile.Needed_Size
         || (Tile.HasHeaders?(Tile.Headers_Pos==Tile.Headers.size() || (!IsEnd && Size-Pos<2)):(Pos==Size)))
            return Begin;
        if (Size-Pos>=2 && BigEndian2int16u(Data+Pos)==Elements::SOP)
        {
            if (Size-Pos<6)
                return Begin;
            Pos+=6;
        }

        //Packet header
        auto Headers=Tile.HasHeaders?Tile.Headers.data():Data;
        auto Headers_Size=Tile.HasHeaders?Tile.Headers.size():Size;
        bits BS(Headers, Headers_Size, Tile.HasHeaders?Tile.Headers_Pos:Pos);
        vector<band> Bands_Save;
        auto Work_Save=Work;
        auto IsEmpty=!BS.Get1();
        int64u Length=0;
        if (!IsEmpty)
        {
            if (Precinct->Bands.empty())
                Precinct_Begin(Tile, *Precinct);
            else
                Bands_Save=Precinct->Bands;
        }
        auto IsOK=IsEmpty || Parse_Packet(*Precinct, Tile.Resolutions[Precinct->Resolution].Style, BS, Length);
        BS.Align();
        if (BS.IsTruncated || BS.Pos>Headers_Size || (!Tile.HasHeaders && !IsEnd && Headers_Size-BS.Pos<2)) //With the EPH marker which may follow
        {
            //Not complete, the packet is parsed again with more data
            if (!IsEmpty)
            {
                IsInvalid=false;
                Work=Work_Save;
                Precinct->Bands.swap(Bands_Save);
            }
            Tile.Needed_Size=2*(Size-Begin);
            return Begin;
        }
        if (!IsOK)
            return Size;
        if (Headers_Size-BS.Pos>=2 && BigEndian2int16u(Headers+BS.Pos)==Elements::EPH)
            BS.Pos+=2;
        (Tile.HasHeaders?Tile.Headers_Pos:Pos)=BS.Pos;
        Tile.Needed_Size=0;
        Tile.Body_Size=Length;
        Precinct->Layer++;
        if (Precinct->Layer==Tile_Params(Tile).Layers)
        {
            Precinct_End(*Precinct);
            Tile.Precincts_Remaining--;
        }
    }
}

//---------------------------------------------------------------------------
// Precinct of the next packet, NULL if all the packets of the progression volumes are parsed
jp2k_passes::precinct* jp2k_passes::Tile_Precinct(tile& Tile)
{
    for (;;)
    {
        for (; Tile.Layer<Tile.Layer_End; Tile.Layer++, Tile.Current=Tile.First)
            for (; Tile.Current<Tile.Last; Tile.Current++)
            {
                auto& Precinct=Tile.Precincts[Tile.Order[Tile.Current]];
                if (Precinct.Layer==Tile.Layer) //Packets already included are not included again
                    return &Precinct;
            }

        //Next precincts
        if (Tile.Last<Tile.Order.size())
        {
            auto Resolution=[&](size_t Pos)
            {
                return Tile.Resolutions[Tile.Precincts[Tile.Order[Pos]].Resolution].Number;
            };
            Tile.First=Tile.Last;
            Tile.Last++;
            if (Tile.Volume.Order<=1)
                while (Tile.Last<Tile.Order.size() && (!Tile.Volume.Order || Resolution(Tile.Last)==Resolution(Tile.First)))
                    Tile.Last++;
            Tile.Current=Tile.First;
            Tile.Layer=0;
            continue;
        }

        //Next progression volume, from the POC marker segments else from the COD marker segment
        const auto& Params=Tile_Params(Tile);
        const auto& POC=Tile_POC(Tile);
        if (Tile.Volumes_Count>=(POC.empty()?1:POC.size()))
            return NULL;
        if (POC.empty())
            Tile.Volume={0, 33, 0, 16384, Params.Layers, Params.Progression};
        else
            Tile.Volume=POC[Tile.Volumes_Count];
        Tile.Volumes_Count++;

        //Precincts in the volume, in the order of the packets
        Tile.Order.clear();
        for (size_t i=0; i<Tile.Precincts.size(); i++)
        {
            const auto& Resolution=Tile.Resolutions[Tile.Precincts[i].Resolution];
            if (Resolution.Number>=Tile.Volume.Resolution_Begin && Resolution.Number<Tile.Volume.Resolution_End
             && Resolution.Component>=Tile.Volume.Component_Begin && Resolution.Component<Tile.Volume.Component_End)
                Tile.Order.push_back((int32u)i);
        }
        Tile.First=0;
        Tile.Last=0;
        Tile.Layer=0;
        Tile.Layer_End=min(Tile.Volume.Layer_End, Params.Layers);
        Work+=Tile.Precincts.size()+(int64u)Tile.Order.size()*Tile.Layer_End;
        if (Work>Work_Max)
            return NULL;
        stable_sort(Tile.Order.begin(), Tile.Order.end(), [&](int32u A_Index, int32u B_Index)
        {
            const auto& A=Tile.Precincts[A_Index];
            const auto& B=Tile.Precincts[B_Index];
            const auto& A_Resolution=Tile.Resolutions[A.Resolution];
            const auto& B_Resolution=Tile.Resolutions[B.Resolution];
            switch (Tile.Volume.Order)
            {
                case 0 : //LRCP
                case 1 : //RLCP
                        return tie(A_Resolution.Number, A_Resolution.Component)<tie(B_Resolution.Number, B_Resolution.Component);
                case 2 : //RPCL
                        return tie(A_Resolution.Number, A.Y, A.X, A_Resolution.Component)<tie(B_Resolution.Number, B.Y, B.X, B_Resolution.Component);
                case 3 : //PCRL
                        return tie(A.Y, A.X, A_Resolution.Component, A_Resolution.Number)<tie(B.Y, B.X, B_Resolution.Component, B_Resolution.Number);
                default: //CPRL
                        return tie(A_Resolution.Component, A.Y, A.X, A_Resolution.Number)<tie(B_Resolution.Component, B.Y, B.X, B_Resolution.Number);
            }
        });
    }
}

//---------------------------------------------------------------------------
// Return false if there are no packets to parse
bool jp2k_passes::Tile_Precincts(tile& Tile)
{
    //Tile
    auto Count_Max=min((size_t)Precincts_Max, (size_t)Precincts_Total_Max-min((size_t)Precincts_Total_Max, Precincts_Total));
    auto Tiles_X=CeilDiv(X1-TileX0, TileWidth);
    auto Tiles_Y=CeilDiv(Y1-TileY0, TileHeight);
    auto Tile_X=TilePart_Tile%Tiles_X;
    auto Tile_Y=TilePart_Tile/Tiles_X;
    if (Tile_Y>=Tiles_Y)
        return Invalid();
    auto Tile_X0=max(TileX0+Tile_X*TileWidth, X0);
    auto Tile_Y0=max(TileY0+Tile_Y*TileHeight, Y0);
    auto Tile_X1=min(TileX0+(Tile_X+1)*TileWidth, X1);
    auto Tile_Y1=min(TileY0+(Tile_Y+1)*TileHeight, Y1);

    for (size_t c=0; c<Components.size(); c++)
    {
        //Parameters
        auto Component=(int16u)c;
        const style* Style=&Main.COD;
        auto Tile_COC=Tile.COC.find(Component);
        auto Main_COC=Main.COC.find(Component);
        if (Tile_COC!=Tile.COC.end())
            Style=&Tile_COC->second;
        else if (Tile.HasCOD)
            Style=&Tile.COD;
        else if (Main_COC!=Main.COC.end())
            Style=&Main_COC->second;
        if (!Style->Transformation)
        {
            IsLossy=true; //Irreversible
            return false;
        }
        const vector<int8u>* Quantization=&Main.QCD;
        auto Tile_QCC=Tile.QCC.find(Component);
        auto Main_QCC=Main.QCC.find(Component);
        if (Tile_QCC!=Tile.QCC.end())
            Quantization=&Tile_QCC->second;
        else if (!Tile.QCD.empty())
            Quantization=&Tile.QCD;
        else if (Main_QCC!=Main.QCC.end())
            Quantization=&Main_QCC->second;
        if (Quantization->empty() || (Quantization->front()&0x1F)) //Reversible transformation is without quantization
        {
            if (Quantization->empty())
                Invalid();
            return false;
        }
        if (Quantization->size()<(size_t)2+3*Style->Levels)
            return Invalid();
        int8u GuardBits=Quantization->front()>>5;
        int8u Shift_ROI=0;
        auto Tile_RGN=Tile.RGN.find(Component);
        auto Main_RGN=Main.RGN.find(Component);
        if (Tile_RGN!=Tile.RGN.end())
            Shift_ROI=Tile_RGN->second;
        else if (Main_RGN!=Main.RGN.end())
            Shift_ROI=Main_RGN->second;

        //Tile-component
        int64u X=Components[c].X;
        int64u Y=Components[c].Y;
        auto C_X0=CeilDiv(Tile_X0, X);
        auto C_Y0=CeilDiv(Tile_Y0, Y);
        auto C_X1=CeilDiv(Tile_X1, X);
        auto C_Y1=CeilDiv(Tile_Y1, Y);

        for (int8u r=0; r<=Style->Levels; r++)
        {
            Work++;
            if (Work>Work_Max)
                return false;

            //Resolution
            auto Scale=((int64u)1)<<(Style->Levels-r);
            auto R_X0=CeilDiv(C_X0, Scale);
            auto R_Y0=CeilDiv(C_Y0, Scale);
            auto R_X1=CeilDiv(C_X1, Scale);
            auto R_Y1=CeilDiv(C_Y1, Scale);
            if (R_X0>=R_X1 || R_Y0>=R_Y1)
                continue;
            int8u P_Width=15, P_Height=15;
            if (!Style->Precincts.empty())
            {
                P_Width=Style->Precincts[r]&0xF;
                P_Height=Style->Precincts[r]>>4;
            }
            int8u Shift=r?1:0;
            if (P_Width<Shift || P_Height<Shift)
                return Invalid();
            auto P_X0=R_X0>>P_Width;
            auto P_Y0=R_Y0>>P_Height;
            auto P_X1=CeilDiv(R_X1, ((int64u)1)<<P_Width);
            auto P_Y1=CeilDiv(R_Y1, ((int64u)1)<<P_Height);
            if (P_X1-P_X0>Count_Max || P_Y1-P_Y0>Count_Max || (P_X1-P_X0)*(P_Y1-P_Y0)>Count_Max-Tile.Precincts.size())
                return false;

            //Parameters
            Tile.Resolutions.emplace_back();
            auto& Resolution=Tile.Resolutions.back();
            Resolution.Component=Component;
            Resolution.Number=r;
            Resolution.Style=Style->Style;
            Resolution.Width=min(Style->Width, (int8u)(P_Width-Shift));
            Resolution.Height=min(Style->Height, (int8u)(P_Height-Shift));
            Resolution.P_Width=P_Width;
            Resolution.P_Height=P_Height;
            for (int8u b=Shift; b<(r?4:1); b++)
            {
                auto Planes=GuardBits+((*Quantization)[1+(r?3*(r-1)+b:0)]>>3);
                Resolution.Planes[b-Shift]=(int16u)((Planes?Planes-1:0)+Shift_ROI); //ROI coefficients are above the other ones
            }
            Resolution.Scale=Scale;
            Resolution.C_X0=C_X0;
            Resolution.C_Y0=C_Y0;
            Resolution.C_X1=C_X1;
            Resolution.C_Y1=C_Y1;
            Resolution.P_X0=P_X0;
            Resolution.P_Y0=P_Y0;
            Resolution.P_X1=P_X1;
            Resolution.Precincts_Begin=Tile.Precincts.size();

            //Precincts
            for (auto p_y=P_Y0; p_y<P_Y1; p_y++)
                for (auto p_x=P_X0; p_x<P_X1; p_x++)
                {
                    Work++;
                    Tile.Precincts.emplace_back();
                    auto& Precinct=Tile.Precincts.back();
                    Precinct.Resolution=(int32u)(Tile.Resolutions.size()-1);
                    Precinct.X=(int32u)max(Tile_X0, (p_x<<P_Width)*Scale*X);
                    Precinct.Y=(int32u)max(Tile_Y0, (p_y<<P_Height)*Scale*Y);
                    Precinct.Layer=0;
                }
        }
    }
    return true;
}

//---------------------------------------------------------------------------
// Sub-bands, when the first packet is parsed
void jp2k_passes::Precinct_Begin(const tile& Tile, precinct& Precinct)
{
    const auto& Resolution=Tile.Resolutions[Precinct.Resolution];
    auto Index=(size_t)(&Precinct-Tile.Precincts.data())-Resolution.Precincts_Begin;
    auto p_x=Resolution.P_X0+Index%(Resolution.P_X1-Resolution.P_X0);
    auto p_y=Resolution.P_Y0+Index/(Resolution.P_X1-Resolution.P_X0);
    int8u Shift=Resolution.Number?1:0;
    for (int8u b=Shift; b<(Resolution.Number?4:1); b++)
    {
        auto B_X=[&](int64u Value)
        {
            auto Offset=(b&1)?Resolution.Scale:0;
            return Value>Offset?CeilDiv(Value-Offset, Resolution.Scale<<Shift):0;
        };
        auto B_Y=[&](int64u Value)
        {
            auto Offset=(b>>1)?Resolution.Scale:0;
            return Value>Offset?CeilDiv(Value-Offset, Resolution.Scale<<Shift):0;
        };
        auto B_X0=max(B_X(Resolution.C_X0), (p_x<<Resolution.P_Width)>>Shift);
        auto B_Y0=max(B_Y(Resolution.C_Y0), (p_y<<Resolution.P_Height)>>Shift);
        auto B_X1=min(B_X(Resolution.C_X1), ((p_x+1)<<Resolution.P_Width)>>Shift);
        auto B_Y1=min(B_Y(Resolution.C_Y1), ((p_y+1)<<Resolution.P_Height)>>Shift);
        if (B_X0>=B_X1 || B_Y0>=B_Y1)
            continue;
        Precinct.Bands.emplace_back();
        auto& Band=Precinct.Bands.back();
        Band.Width=(size_t)(CeilDiv(B_X1, ((int64u)1)<<Resolution.Width)-(B_X0>>Resolution.Width));
        Band.Height=(size_t)(CeilDiv(B_Y1, ((int64u)1)<<Resolution.Height)-(B_Y0>>Resolution.Height));
        Band.Planes=Resolution.Planes[b-Shift];
    }
}

//---------------------------------------------------------------------------
// Coding passes, when the last packet is parsed
void jp2k_passes::Precinct_End(precinct& Precinct)
{
    for (const auto& Band : Precinct.Bands)
        for (const auto& Block : Band.Blocks)
        {
            if (!Block.Passes || Block.Kind==Kind_HT_Placeholders)
                continue; //Nothing coded, it is not possible to know if all bits are 0
            if (Block.ZeroPlanes>=Band.Planes)
                continue; //No bit-plane, all bits are 0
            auto Passes=3*(int32u)(Band.Planes-Block.ZeroPlanes)-2; //Up to the cleanup pass of the last bit-plane
            if (Block.Kind==Kind_HT)
            {
                //HT, the last HT set with data is decoded, it is complete if its HT cleanup pass is for the last bit-plane
                if (Block.Passes>Passes+2)
                    Invalid();
                if (Block.Cleanup<Passes)
                    IsLossy=true;
            }
            else
            {
                if (Block.Passes>Passes)
                    Invalid();
                if (Block.Passes<Passes)
                    IsLossy=true;
            }
        }
    vector<band>().swap(Precinct.Bands);
}

//---------------------------------------------------------------------------
// After the first bit of the packet header
bool jp2k_passes::Parse_Packet(precinct& Precinct, int8u Style, bits& BS, int64u& Length)
{
    bool IsMixed=(Style&0xC0)==0xC0;
    for (auto& Band : Precinct.Bands)
    {
        Work+=(int64u)Band.Width*Band.Height;
        if (Work>Work_Max)
            return false;
        if (Band.Blocks.empty())
        {
            Band.Inclusion.Init(Band.Width, Band.Height);
            Band.ZeroPlanes.Init(Band.Width, Band.Height);
            Band.Blocks.resize(Band.Width*Band.Height);
        }
        for (size_t i=0; i<Band.Blocks.size(); i++)
        {
            auto& Block=Band.Blocks[i];

            //Inclusion
            if (Block.Passes)
            {
                if (!BS.Get1())
                    continue;
            }
            else
            {
                auto X=i%Band.Width;
                auto Y=i/Band.Width;
                if (!Band.Inclusion.Parse(BS, X, Y, (int32u)Precinct.Layer+1))
                    continue;
                while (!Band.ZeroPlanes.Parse(BS, X, Y, (int32u)Block.ZeroPlanes+1))
                {
                    Block.ZeroPlanes++;
                    if (Block.ZeroPlanes>Band.Planes)
                        return Invalid();
                }
                if (Style&0x40)
                    Block.Kind=Kind_HT_Placeholders;
            }

            //Count of coding passes
            int32u Passes=1;
            if (BS.Get1())
            {
                Passes++;
                if (BS.Get1())
                {
                    auto Value=(int32u)BS.Get(2);
                    Passes=3+Value;
                    if (Value==3)
                    {
                        Value=(int32u)BS.Get(5);
                        Passes=6+Value;
                        if (Value==31)
                            Passes=37+(int32u)BS.Get(7);
                    }
                }
            }

            //Length
            while (BS.Get1())
            {
                Block.LengthBits++;
                if (Block.LengthBits>=24)
                    return Invalid();
            }
            if (Block.Kind==Kind_HT_Placeholders)
            {
                //Placeholder passes then the first HT cleanup pass, or only placeholder passes (no data), or a block coded with ISO/IEC 15444-1 if mixed
                //The first HT cleanup pass is the last one with an index multiple of 3, with a length not starting with 0 if mixed
                auto Cleanup_Passes=Passes-(Block.Passes+Passes-1)%3;
                int32u Bits=0;
                int64u Value=0;
                if (Cleanup_Passes && Cleanup_Passes<=Passes)
                {
                    Bits=Block.LengthBits+Log2(Cleanup_Passes);
                    Value=BS.Get(Bits);
                }
                if (Value && (!IsMixed || (Block.LengthBits>3 && Value>1 && !(Value>>(Bits-1)))))
                {
                    if (Value<2)
                        return Invalid();
                    Length+=Value;
                    Block.Passes+=Cleanup_Passes;
                    Block.Cleanup=Block.Passes;
                    Block.Kind=Kind_HT;
                    Passes-=Cleanup_Passes;
                }
                else
                {
                    //All passes in 1 codeword segment
                    auto Bits_Total=Block.LengthBits+Log2(Passes);
                    Value=(Value<<(Bits_Total-Bits))|BS.Get(Bits_Total-Bits);
                    if (Value)
                    {
                        if (!IsMixed)
                            return Invalid(); //Placeholder passes have no data
                        Length+=Value;
                        Block.Kind=Kind_Part1;
                    }
                    Block.Passes+=Passes;
                    continue;
                }
            }
            if (Block.Kind==Kind_HT)
            {
                //HT sets: HT cleanup pass in a codeword segment, then HT SigProp and HT MagRef passes in another one
                while (Passes)
                {
                    auto Index=Block.Passes%3;
                    auto Count=Index?min(3-Index, Passes):1;
                    auto Value=BS.Get(Block.LengthBits+Log2(Count));
                    if (!Index && Value)
                    {
                        if (Value<2)
                            return Invalid();
                        Block.Cleanup=Block.Passes+1;
                    }
                    Length+=Value;
                    Block.Passes+=Count;
                    Passes-=Count;
                }
                continue;
            }
            if (IsMixed)
                Style&=~0x05; //Neither selective arithmetic coding bypass nor termination on each coding pass with mixed
            while (Passes)
            {
                auto Count=Passes; //In the same codeword segment
                if (Style&0x04) //Termination on each coding pass
                    Count=1;
                else if (Style&0x01) //Selective arithmetic coding bypass
                {
                    if (Block.Passes<10)
                        Count=10-Block.Passes;
                    else
                        Count=(Block.Passes-10)%3?1:2;
                    Count=min(Count, Passes);
                }
                Length+=BS.Get(Block.LengthBits+Log2(Count));
                Block.Passes+=Count;
                Passes-=Count;
            }
        }
    }
    return true;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
File_Jpeg::File_Jpeg()
{
    //Config
    #if MEDIAINFO_EVENTS
        ParserIDs[0]=MediaInfo_Parser_Jpeg;
        StreamIDs_Width[0]=0;
    #endif //MEDIAINFO_EVENTS
    #if MEDIAINFO_TRACE
        Trace_Layers_Update(8); //Stream
    #endif //MEDIAINFO_TRACE
    MustSynchronize=true;
    StreamSource=IsStream;
    PacketMustAlwaysBeComplete=false;

    //In
    StreamKind=Stream_Image;
    Interlaced=false;
    MxfContentKind=(int8u)-1;
    #if MEDIAINFO_DEMUX
    FrameRate=0;
    #endif //MEDIAINFO_DEMUX
}

//---------------------------------------------------------------------------
File_Jpeg::~File_Jpeg()
{
}

//***************************************************************************
// Streams management
//***************************************************************************

//---------------------------------------------------------------------------
void File_Jpeg::Streams_Accept()
{
    if (!IsSub)
    {
        TestContinuousFileNames();
        if (Config->File_Names.size() > 1 || Config->File_IsReferenced_Get())
            StreamKind = Stream_Video;
        if (!Count_Get(StreamKind))
            Stream_Prepare(StreamKind);
        if (Config->File_Names.size() > 1)
            Fill(Stream_Video, StreamPos_Last, Video_FrameCount, Config->File_Names.size());
    }
    else
        Stream_Prepare(StreamKind);

    //Configuration
    Buffer_MaximumSize=64*1024*1024; //Some big frames are possible (e.g YUV 4:2:2 10 bits 1080p)
}

//---------------------------------------------------------------------------
void File_Jpeg::Streams_Accept_PerImage(const seek_item& Item)
{
    string MuxingMode, Format;
    if (Item.Mime.empty() || !Item.Mime.rfind("image/", 0)) {
        Stream_Prepare(StreamKind);
        if (!Item.Mime.empty()) {
            Format = Item.Mime.substr(6);
            if (Format == "jpeg") {
                Format = "JPEG";
            }
            if (Format == "heic") {
                Format = "HEVC";
                MuxingMode = "HEIF";
            }
            if (Format == "avif") {
                Format = "AV1";
                MuxingMode = "HEIF";
            }
        }
    }
    else if (!Item.Mime.rfind("video/", 0)) {
        Stream_Prepare(Stream_Video); // the content may or may not have audio or other content, but we can not know so let's put that this way for the moment
        Format = Item.Mime.substr(6); // Format of the container, until we parse the content
        {
            if (Format == "mp4") {
                Format.clear();
                MuxingMode = "MP4";
            }
            if (Format == "quicktime") {
                Format.clear();
                MuxingMode = "QuickTime";
            }
        }
    }
    else {
        Stream_Prepare(Stream_Other);
        Format = Item.Mime;
    }
    Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), Format);
    Fill(StreamKind_Last, StreamPos_Last, "Type", Item.Type[0]);
    Fill(StreamKind_Last, StreamPos_Last, "Type", Item.Type[1]);
    Fill(StreamKind_Last, StreamPos_Last, "MuxingMode", Item.MuxingMode[0]);
    Fill(StreamKind_Last, StreamPos_Last, "MuxingMode", Item.MuxingMode[1]);
    Fill(StreamKind_Last, StreamPos_Last, "MuxingMode", MuxingMode);
}

//---------------------------------------------------------------------------
void File_Jpeg::GainMap_Merge(size_t StreamPos)
{
    // Sources in order of precedence: ISO 21496-1, Adobe XMP, Apple XMP
    vector<pair<File__Analyze*, size_t>> Sources;
    if (GainMap_Parser) {
        for (size_t i = 0; i < GainMap_Parser->Count_Get(StreamKind); i++)
            Sources.emplace_back(GainMap_Parser.get(), i);
    }
    if (GainMap_Xmp_Parser) {
        for (size_t i = 0; i < GainMap_Xmp_Parser->Count_Get(StreamKind); i++)
            Sources.emplace_back(GainMap_Xmp_Parser.get(), i);
    }
    if (Sources.empty()) {
        GainMap_Parser.reset();
        GainMap_Xmp_Parser.reset();
        return;
    }

    // Values from the first source having values, the other ones must have the same values
    static const char* const Fields[] = {
        "GainMap_BaseHeadroom",
        "GainMap_AlternateHeadroom",
        "GainMap_Min",
        "GainMap_Max",
        "GainMap_Gamma",
        "GainMap_BaseOffset",
        "GainMap_AlternateOffset",
        "GainMap_UseBaseColorSpace",
    };
    auto HasValues = [&](const pair<File__Analyze*, size_t>& Source) {
        for (const auto Field : Fields)
            if (!Source.first->Retrieve_IsEmpty(StreamKind, Source.second, Field))
                return true;
        return false;
    };
    auto ToValues = [](const string& Value) {
        vector<float64> Values;
        for (const auto& Item : Text_Split(Value))
            Values.push_back(Variant(Item).To_float64());
        return Values;
    };
    auto IsSame = [&](const string& Value1, const string& Value2) {
        if (Value1 == Value2)
            return true;
        auto Values1 = ToValues(Value1);
        auto Values2 = ToValues(Value2);
        if (Values1.size() == 1 && Values2.size() > 1)
            Values1.resize(Values2.size(), Values1[0]);
        if (Values2.size() == 1 && Values1.size() > 1)
            Values2.resize(Values1.size(), Values2[0]);
        if (Values1.size() != Values2.size())
            return false;
        for (size_t i = 0; i < Values1.size(); i++) {
            const auto Difference = fabs(Values1[i] - Values2[i]);
            const auto Tolerance = max(0.0001, 0.001 * max(fabs(Values1[i]), fabs(Values2[i]))); // Rounding of decimal and rational values
            if (Difference > Tolerance)
                return false;
        }
        return true;
    };

    size_t Reference = (size_t)-1;
    for (size_t i = 0; i < Sources.size(); i++) {
        if (HasValues(Sources[i])) {
            Reference = i;
            break;
        }
    }
    if (Reference != (size_t)-1) {
        const auto& Source = Sources[Reference];
        Merge(*Source.first, StreamKind, Source.second, StreamPos);
        const auto Reference_Format = Source.first->Retrieve_Value(StreamKind, Source.second, "GainMap_Format").To_UTF8();
        for (size_t i = 0; i < Sources.size(); i++) {
            if (i == Reference)
                continue;
            const auto& Other = Sources[i];
            const auto Other_Format = Other.first->Retrieve_Value(StreamKind, Other.second, "GainMap_Format").To_UTF8();
            for (const auto Field : Fields) {
                const auto Value = Retrieve_Value(StreamKind, StreamPos, Field).To_UTF8();
                const auto Other_Value = Other.first->Retrieve_Value(StreamKind, Other.second, Field).To_UTF8();
                if (Value.empty() || Other_Value.empty() || IsSame(Value, Other_Value))
                    continue;
                const auto Name = string(Field + 8); // Without "GainMap_"
                Fill_Conformance(conformance::Jpeg_GainMap_Mismatch, {{"name", Name}, {"actual_format", Other_Format}, {"expected_format", Reference_Format}, {"actual", Other_Value}, {"expected", Value}}, {}, StreamKind, StreamPos);
            }
        }
    }

    // List of formats
    bool IsFirst = true;
    for (const auto& Source : Sources) {
        Fill(StreamKind, StreamPos, "GainMap_Format", Source.first->Retrieve_Value(StreamKind, Source.second, "GainMap_Format"), IsFirst);
        IsFirst = false;
    }

    GainMap_Parser.reset();
    GainMap_Xmp_Parser.reset();
}

//---------------------------------------------------------------------------
void File_Jpeg::Streams_Finish()
{
    if (Jp2k_Data_IsParsing && Config->ParseSpeed>=1.0) //The end of the data is missing
        Jp2k_Frame_End();

    if (Data_Size != (int64u)-1)
        Data_Size += Data_File_Size_Count * File_Size - Data_File_Size; //The size of the file may have been unknown when the data was found
    Data_File_Size = 0;
    Data_File_Size_Count = 0;

    for (auto& Item : Seek_Items_WithoutFirstImageOffset) {
        if (Item.second.Size < Data_Size) //Else the other image is not in the file
            Data_Size -= Item.second.Size;
    }

    Streams_Finish_PerImage();

    for (auto& Item : Seek_Items_WithoutFirstImageOffset) {
        Streams_Accept_PerImage(Item.second);
        Fill(StreamKind_Last, StreamPos_Last, "StreamSize", Item.second.Size);
    }
}

//---------------------------------------------------------------------------
void File_Jpeg::Streams_Finish_PerImage()
{
    if (Data_Size && Data_Size != (int64u)-1) {
        if (StreamKind == Stream_Video && !IsSub && File_Size != (int64u)-1 && !Config->File_Sizes.empty())
            Fill(Stream_Video, 0, Video_StreamSize, File_Size - (File_Size - Data_Size) * Config->File_Sizes.size()); //We guess that the metadata part has a fixed size
        if (StreamKind == Stream_Image && (IsSub || File_Size != (int64u)-1)) {
            Fill(Stream_Image, StreamPos_Last, Image_StreamSize, Data_Size);
            Data_Size = 0;
        }
    }

    auto CurrentMainStream = StreamPos_Last;

    #if defined(MEDIAINFO_EXIF_YES)
    if (Exif_Parser) {
        if (CurrentMainStream == 0)
            Merge_Tags(*Exif_Parser, Tags_Exif);
        Merge(*Exif_Parser, StreamKind, 0, CurrentMainStream);
        size_t Count = Exif_Parser->Count_Get(StreamKind);
        for (size_t i = 1; i < Count; ++i) {
            Merge(*Exif_Parser, StreamKind, i, StreamPos_Last + 1, false);
            if (Seek_Items_PrimaryStreamPos) {
                Fill(StreamKind, StreamPos_Last, "MuxingMode_MoreInfo", "Muxed in Image #" + to_string(Seek_Items_PrimaryStreamPos + 1));
            }
        }
        Exif_Parser.reset();
    }
    #endif
    #if defined(MEDIAINFO_PSD_YES)
    if (PSD_Parser) {
        if (CurrentMainStream == 0)
            Merge_Tags(*PSD_Parser, Tags_Photoshop);
        Merge(*PSD_Parser, StreamKind, 0, CurrentMainStream);
        size_t Count = PSD_Parser->Count_Get(StreamKind);
        for (size_t i = 1; i < Count; ++i) {
            Merge(*PSD_Parser, StreamKind, i, StreamPos_Last + 1, false);
        }
        PSD_Parser.reset();
    }
    #endif
    #if defined(MEDIAINFO_ICC_YES)
    if (ICC_Parser) {
        Merge(*ICC_Parser, StreamKind, 0, CurrentMainStream);
        ICC_Parser.reset();
    }
    #endif
    GainMap_Merge(CurrentMainStream);
    for (const auto& Item : XmpExt_List)
    {
        if (Item.second.Parser) {
            Item.second.Parser->Finish();
            if (CurrentMainStream == 0) {
                Merge_Tags(*Item.second.Parser, Tags_Xmp);
                Merge(*Item.second.Parser, false);
            }
        }
    }
    XmpExt_List.clear();
    for (const auto& Item : JpegXtExt_List)
    {
        if (Item.second.Parser) {
            Open_Buffer_Finalize(Item.second.Parser.get());
            if (CurrentMainStream == 0) {
                Merge(*Item.second.Parser, Stream_General, 0, 0);
                Merge(*Item.second.Parser, false);
            }
        }
    }
    JpegXtExt_List.clear();
}

//***************************************************************************
// Static stuff
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Jpeg::FileHeader_Begin()
{
    //Element_Size
    if (Buffer_Size<3)
        return false; //Must wait for more data

    if (Buffer[2]!=0xFF
     || (CC2(Buffer)!=Elements::SOI
      && CC2(Buffer)!=Elements::SOC))
    {
        Reject("JPEG");
        return false;
    }

    //All should be OK...
    return true;
}

//***************************************************************************
// Buffer - Synchro
//***************************************************************************

//---------------------------------------------------------------------------
bool File_Jpeg::Synchronize()
{
    //Synchronizing
    while(Buffer_Offset+2<=Buffer_Size && (Buffer[Buffer_Offset  ]!=0xFF
                                        || Buffer[Buffer_Offset+1]==0x00))
        Buffer_Offset++;

    if (Buffer_Offset+1==Buffer_Size &&  Buffer[Buffer_Offset  ]!=0xFF)
        Buffer_Offset++;

    if (Buffer_Offset+2>Buffer_Size)
        return false;

    //Synched is OK
    Synched=true;
    return true;
}

//---------------------------------------------------------------------------
bool File_Jpeg::Synched_Test()
{
    if (SOS_SOD_Parsed)
        return true; ///No sync after SOD

    //Must have enough buffer for having header
    if (Buffer_Offset+2>Buffer_Size)
        return false;

    //Quick test of synchro
    if (Buffer[Buffer_Offset]!=0xFF)
    {
        Synched=false;
        return true;
    }

    //We continue
    return true;
}

//---------------------------------------------------------------------------
void File_Jpeg::Synched_Init()
{
    APP0_JFIF_Parsed=false;
    SOS_SOD_Parsed=false;
    CME_Text_Parsed=false;
    Data_Size=0;
    Data_File_Size=0;
    Data_File_Size_Count=0;
    APPE_Adobe0_transform=(int8u)-1;
}

//***************************************************************************
// Buffer - Demux
//***************************************************************************

//---------------------------------------------------------------------------
#if MEDIAINFO_DEMUX
bool File_Jpeg::Demux_UnpacketizeContainer_Test()
{
    if (Packet_RemainingSize || Packet_IsContinued)
        return true; //Packets are complete if there is a demux, and the search of the fields needs a complete packet

    if (!IsSub)
    {
        if (!Status[IsAccepted])
        {
            Accept();
            if (Config->Demux_EventWasSent)
                return false;
        }
        if (Config->File_Names.size()>1)
            return Demux_UnpacketizeContainer_Test_OneFramePerFile();
    }

    if (Interlaced && Buffer_Offset==0)
    {
        bool StartIsFound=false;
        while (Demux_Offset+2<=Buffer_Size)
        {
            int16u code=BigEndian2int16u(Buffer+Demux_Offset);
            Demux_Offset+=2;
            switch (code)
            {
                case Elements::SOD  :   //JPEG-2000 start
                                        StartIsFound=true;
                                        break;
                case Elements::TEM  :
                case Elements::RST0 :
                case Elements::RST1 :
                case Elements::RST2 :
                case Elements::RST3 :
                case Elements::RST4 :
                case Elements::RST5 :
                case Elements::RST6 :
                case Elements::RST7 :
                case Elements::SOC  :
                case Elements::SOI  :
                case Elements::EOI  :
                             break;
                default   :
                            if (Demux_Offset+2>Buffer_Size)
                                break;
                            {
                            int16u size=BigEndian2int16u(Buffer+Demux_Offset);
                            if (Demux_Offset+2+size>Buffer_Size)
                                break;
                            Demux_Offset+=size;
                            if (code==Elements::SOS) //JPEG start
                                StartIsFound=true;
                            }
            }
            if (StartIsFound)
                break;
        }

        while (Demux_Offset+2<=Buffer_Size)
        {
            while (Demux_Offset<Buffer_Size && Buffer[Demux_Offset]!=0xFF)
                Demux_Offset++;
            if (Demux_Offset+2<=Buffer_Size && Buffer[Demux_Offset+1]==0xD9) //EOI (JPEG 2000)
                break;
            Demux_Offset++;
        }
        if (Demux_Offset+2<=Buffer_Size)
            Demux_Offset+=2;
    }
    else
        Demux_Offset=Buffer_Size;

    if (Interlaced)
    {
        if (Field_Count==0 && FrameRate && Demux_Offset!=Buffer_Size)
            FrameRate*=2; //Now field rate
        if (FrameRate)
            FrameInfo.DUR=float64_int64s(1000000000/FrameRate); //Actually, field or frame rate
    }

    Demux_UnpacketizeContainer_Demux();

    if (Interlaced)
    {
        if (FrameInfo.DTS!=(int64u)-1 && FrameInfo.DUR!=(int64u)-1)
            FrameInfo.DTS+=FrameInfo.DUR;
    }

    return true;
}
#endif //MEDIAINFO_DEMUX

//***************************************************************************
// Buffer - Global
//***************************************************************************

//---------------------------------------------------------------------------
void File_Jpeg::Read_Buffer_Unsynched()
{
    SOS_SOD_Parsed=false;
    SOS_SOD_IsContinued=false;
    Jp2k_Data_IsParsing=false;
    Jp2k_Data_IsParsed=false;
    Jp2k_Passes.reset();
    Jp2k_Field2_Start.clear();
    Data_Size=(int64u)-1;

    Read_Buffer_Unsynched_OneFramePerFile();
}

//---------------------------------------------------------------------------
void File_Jpeg::Read_Buffer_Continue()
{
    if (Config->ParseSpeed>=1.0 && IsSub && Status[IsFilled] && Buffer_Size && !Packet_IsContinued && (FrameIsAlwaysComplete || MxfContentKind==(int8u)-1)) //In MXF, a frame may be parsed in parts
    {
        #if MEDIAINFO_DEMUX
            if (Buffer_TotalBytes<Demux_TotalBytes)
            {
                Skip_XX(Demux_TotalBytes-Buffer_TotalBytes,     "Data"); //We currently don't want to parse data during demux
                Param_Info1(Frame_Count);
                if (Interlaced)
                {
                    Field_Count++;
                    Field_Count_InThisBlock++;
                }
                if (!Interlaced || Field_Count%2==0)
                {
                    Frame_Count++;
                    if (Frame_Count_NotParsedIncluded!=(int64u)-1)
                        Frame_Count_NotParsedIncluded++;
                }
                return;
            }
        #endif //MEDIAINFO_DEMUX

        #if MEDIAINFO_DEMUX
        if (!Demux_UnpacketizeContainer)
        #endif //MEDIAINFO_DEMUX
        {
            Packet_Skip();
            Skip_XX(Buffer_Size,                                    "Data"); //We currently don't want to parse data during demux
            Param_Info1(Frame_Count);
            if (Interlaced)
                Field_Count+=2;
            Frame_Count++;
            if (Frame_Count_NotParsedIncluded!=(int64u)-1)
                Frame_Count_NotParsedIncluded++;
        }
    }
}

//***************************************************************************
// Buffer - Per element
//***************************************************************************

//---------------------------------------------------------------------------
void File_Jpeg::Header_Parse()
{
    if (Parsing_NonJPEG) {
        const auto& Item = Seek_Items[Parsing_NonJPEG];
        auto Size = Item.Size ? Item.Size : (File_Size - (File_Offset + Buffer_Offset));
        Header_Fill_Size(Size);
        return;
    }
    if (SOS_SOD_Parsed)
    {
        Header_Fill_Code(0, "Data");
        if (!Header_Parser_Fill_Size())
        {
            Element_WaitForMoreData();
            return;
        }
        return;
    }

    //Parsing
    int16u code, size;
    Get_B2 (code,                                               "Marker");
    switch (code)
    {
        case Elements::SOI:
            Seek_Items_PrimaryStreamPos = StreamPos_Last == (size_t)-1 ? 0 : StreamPos_Last;
            [[fallthrough]];
        case Elements::TEM :
        case Elements::RE30 :
        case Elements::RE31 :
        case Elements::RE32 :
        case Elements::RE33 :
        case Elements::RE34 :
        case Elements::RE35 :
        case Elements::RE36 :
        case Elements::RE37 :
        case Elements::RE38 :
        case Elements::RE39 :
        case Elements::RE3A :
        case Elements::RE3B :
        case Elements::RE3C :
        case Elements::RE3D :
        case Elements::RE3E :
        case Elements::RE3F :
        case Elements::RST0 :
        case Elements::RST1 :
        case Elements::RST2 :
        case Elements::RST3 :
        case Elements::RST4 :
        case Elements::RST5 :
        case Elements::RST6 :
        case Elements::RST7 :
        case Elements::SOC  :
        case Elements::SOD  :
        case Elements::EOI  :
                    size=0; break;
        default   : Get_B2 (size,                               "Fl - Frame header length");
    }

    //Filling
    Header_Fill_Code2(code, To_Text_CC2(code));
    Header_Fill_Size(2+size);
}

//---------------------------------------------------------------------------
bool File_Jpeg::Header_Parser_Fill_Size()
{
    //Look for next Sync word
    if (Buffer_Offset_Temp==0) //Buffer_Offset_Temp is not 0 if Header_Parse_Fill_Size() has already parsed first frames
        Buffer_Offset_Temp=Buffer_Offset;

    #if MEDIAINFO_DEMUX
        if (Buffer_TotalBytes+2<Demux_TotalBytes)
            Buffer_Offset_Temp=(size_t)(Demux_TotalBytes-(Buffer_TotalBytes+2));
    #endif //MEDIAINFO_DEMUX

    while (Buffer_Offset_Temp+2<=Buffer_Size)
    {
        const auto Marker=(const int8u*)memchr(Buffer+Buffer_Offset_Temp, 0xFF, Buffer_Size-Buffer_Offset_Temp);
        Buffer_Offset_Temp=Marker?(size_t)(Marker-Buffer):Buffer_Size;
        if (Buffer_Offset_Temp+2>Buffer_Size || Buffer[Buffer_Offset_Temp+1]==0xD9) //EOI, or to be continued with the next data
            break;
        Buffer_Offset_Temp++;
    }

    //First JPEG 2000 codestream
    if (Jp2k_Data_IsParsing)
    {
        int64u Needed;
        Jp2k_Data_IsParsing=!Jp2k_Data_Parse(File_Offset+Buffer_Offset, Needed);
        if (Jp2k_Data_IsParsing)
        {
            //Data up to the one still needed, or up to EOC
            auto End=Buffer_Offset_Temp+2>Buffer_Size?(Buffer_Size-(Buffer[Buffer_Size-1]==0xFF?1:0)):Buffer_Offset_Temp;
            if (End>Needed-File_Offset)
                End=(size_t)(Needed-File_Offset);
            if (End<=Buffer_Offset)
                return false;
            SOS_SOD_IsContinued=true;
            Header_Fill_Size(End-Buffer_Offset);
            Buffer_Offset_Temp=0;
            return true;
        }
        Jp2k_Data_IsParsed=true;
    }

    //Must wait more data?
    if (Buffer_Offset_Temp+2>Buffer_Size)
    {
        if (/*FrameIsAlwaysComplete ||*/ File_Offset+Buffer_Size>=File_Size)
            Buffer_Offset_Temp=Buffer_Size; //We are sure that the next bytes are a start
        else if (Jp2k_Data_IsParsed || (Buffer_Offset+1<Buffer_Size && Element_CanBeInParts()))
        {
            Buffer_Offset_Temp=Buffer_Size-(Buffer[Buffer_Size-1]==0xFF?1:0); //This data is not needed
            SOS_SOD_IsContinued=true;
        }
        else
            return false;
    }

    //OK, we continue
    Header_Fill_Size(Buffer_Offset_Temp-Buffer_Offset);
    Buffer_Offset_Temp=0;
    return true;
}

//---------------------------------------------------------------------------
void File_Jpeg::Data_Parse()
{
    #define CASE_INFO(_NAME, _DETAIL) \
        case Elements::_NAME : Element_Info1(#_NAME); Element_Info1(_DETAIL); _NAME(); break;

    //Parsing
    if (Parsing_NonJPEG) {
        const auto& Item = Seek_Items[Parsing_NonJPEG];
        Element_Name(Item.Mime.c_str());
        Element_Info1(Item.MuxingMode[0].c_str());
        Element_Info1(Item.MuxingMode[1].c_str());
        Element_Info1(Item.Type[0].c_str());
        Element_Info1(Item.Type[1].c_str());
        #if defined(MEDIAINFO_MPEG4_YES)
        File__Analyze* MI;
        if (Item.Mime == "image/heic"
         || Item.Mime == "image/avif"
         || Item.Mime == "video/mp4"
         || Item.Mime == "video/quicktime") {
            MI = new File_Mpeg4;
        }
        else {
            MI = new File__MultipleParsing;
        }
        Open_Buffer_Init(MI);
        Open_Buffer_Continue(MI);
        Open_Buffer_Finalize(MI);
        stream_t StreamKind_First = Stream_General;
        size_t StreamPos_First = 0;
        const auto& MuxingMode = MI->Retrieve(Stream_General, 0, General_Format);
        for (size_t StreamKind = Stream_General + 1; StreamKind < Stream_Max; StreamKind++) {
            const auto StreamCount = MI->Count_Get((stream_t)StreamKind);
            for (size_t Pos = 0; Pos < StreamCount; Pos++) {
                Stream_Prepare((stream_t)StreamKind);
                Fill(StreamKind_Last, StreamPos_Last, "Type", Item.Type[0]);
                Fill(StreamKind_Last, StreamPos_Last, "Type", Item.Type[1]);
                Fill(StreamKind_Last, StreamPos_Last, "MuxingMode", Item.MuxingMode[0]);
                Fill(StreamKind_Last, StreamPos_Last, "MuxingMode", Item.MuxingMode[1]);
                Fill(StreamKind_Last, StreamPos_Last, "MuxingMode", MuxingMode);
                Merge(*MI, StreamKind_Last, Pos, StreamPos_Last);
                if (StreamKind_First == Stream_General) {
                    StreamKind_First = StreamKind_Last;
                    StreamPos_First = StreamPos_Last;
                    for (auto& Item2 : Seek_Items) {
                        if (Item2.second.DependsOnFileOffset == File_Offset + Buffer_Offset) {
                            Item2.second.DependsOnStreamPos = StreamPos_Last;
                        }
                    }
                    if (Item.DependsOnStreamPos) {
                        Fill(StreamKind_Last, StreamPos_Last, "MuxingMode_MoreInfo", "Muxed in Image #" + to_string(Item.DependsOnStreamPos + 1));
                    }
                }
                else {
                    const char* StreamKind_String;
                    switch (StreamKind_First) {
                    case Stream_Video: StreamKind_String = "Video"; break;
                    case Stream_Audio: StreamKind_String = "Audio"; break;
                    case Stream_Text: StreamKind_String = "Text"; break;
                    case Stream_Other: StreamKind_String = "Other"; break;
                    case Stream_Image: StreamKind_String = "Image"; break;
                    default: StreamKind_String = nullptr;
                    }
                    if (StreamKind_String) {
                        Fill(StreamKind_Last, StreamPos_Last, "MuxingMode_MoreInfo", fmt::format("Muxed in {} #{}", StreamKind_String, StreamPos_First + 1));
                    }
                }
            }
        }
        if (StreamKind_First == Stream_General) {
            Streams_Accept_PerImage(Item);
        }
        delete MI;
        #else
        Skip_UTF8(Element_Size - Element_Offset,                "(Unknown)");
        #endif
        Finish("JPEG");
        return;
    }
    if (SOS_SOD_Parsed)
    {
        Skip_XX(Element_Size,                                   "Data");
        SOS_SOD_Parsed=SOS_SOD_IsContinued;
        SOS_SOD_IsContinued=false;
        if (Jp2k_Data_IsParsed)
            Jp2k_Frame_End();
        return;
    }
    #if MEDIAINFO_CONFORMANCE
        Jp2k_MainHeader_Parse();
    #endif //MEDIAINFO_CONFORMANCE
    switch (Element_Code)
    {
        CASE_INFO(TEM ,                                         "TEM");
        CASE_INFO(RE30,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE31,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE32,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE33,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE34,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE35,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE36,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE37,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE38,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE39,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE3A,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE3B,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE3C,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE3D,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE3E,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE3F,                                         "Reserved"); //JPEG 2000
        CASE_INFO(RE44,                                         "Reserved"); //JPEG 2000
        CASE_INFO(SOC ,                                         "Start of codestream"); //JPEG 2000
        CASE_INFO(CAP ,                                         "Extended capabilities"); //JPEG 2000
        CASE_INFO(SIZ ,                                         "Image and tile size"); //JPEG 2000
        CASE_INFO(COD ,                                         "Coding style default"); //JPEG 2000
        CASE_INFO(COC ,                                         "Coding style component"); //JPEG 2000
        CASE_INFO(TLM ,                                         "Tile-part lengths, main header"); //JPEG 2000
        CASE_INFO(PLM ,                                         "Packet length, main header"); //JPEG 2000
        CASE_INFO(PLT ,                                         "Packet length, tile-part header"); //JPEG 2000
        CASE_INFO(CPF ,                                         "Corresponding Profile"); //JPEG 2000 HT
        CASE_INFO(QCD ,                                         "Quantization default"); //JPEG 2000
        CASE_INFO(QCC ,                                         "Quantization component "); //JPEG 2000
        CASE_INFO(RGN ,                                         "Region-of-interest"); //JPEG 2000
        CASE_INFO(POC ,                                         "Progression order change"); //JPEG 2000
        CASE_INFO(PPM ,                                         "Packed packet headers, main header"); //JPEG 2000
        CASE_INFO(PPT ,                                         "Packed packet headers, tile-part header"); //JPEG 2000
        CASE_INFO(CRG ,                                         "Component registration"); //JPEG 2000
        CASE_INFO(CME ,                                         "Comment and extension"); //JPEG 2000
        CASE_INFO(SEC ,                                         "Security"); //JPEG 2000 Secure
        CASE_INFO(EPB ,                                         "Error protection block"); //JPEG 2000 Wireless
        CASE_INFO(ESD ,                                         "Error sensitivity descriptor"); //JPEG 2000 Wireless
        CASE_INFO(EPC ,                                         "Error Protection Capability"); //JPEG 2000 Wireless
        CASE_INFO(RED ,                                         "Residual error descriptor"); //JPEG 2000 Wireless
        CASE_INFO(SOT ,                                         "Start of tile-part"); //JPEG 2000
        CASE_INFO(SOP ,                                         "Start of packet"); //JPEG 2000
        CASE_INFO(EPH ,                                         "End of packet header"); //JPEG 2000
        CASE_INFO(SOD ,                                         "Start of data"); //JPEG 2000
        CASE_INFO(ISEC,                                         "In-codestream security"); //JPEG 2000 Secure
        CASE_INFO(SOF0,                                         "Baseline DCT (Huffman)");
        CASE_INFO(SOF1,                                         "Extended sequential DCT (Huffman)");
        CASE_INFO(SOF2,                                         "Progressive DCT (Huffman)");
        CASE_INFO(SOF3,                                         "Lossless (sequential) (Huffman)");
        CASE_INFO(DHT ,                                         "Define Huffman Tables");
        CASE_INFO(SOF5,                                         "Differential sequential DCT (Huffman)");
        CASE_INFO(SOF6,                                         "Differential progressive DCT (Huffman)");
        CASE_INFO(SOF7,                                         "Differential lossless (sequential) (Huffman)");
        CASE_INFO(JPG ,                                         "Reserved for JPEG extensions");
        CASE_INFO(SOF9,                                         "Extended sequential DCT (Arithmetic)");
        CASE_INFO(SOFA,                                         "Progressive DCT (Arithmetic)");
        CASE_INFO(SOFB,                                         "Lossless (sequential) (Arithmetic)");
        CASE_INFO(DAC ,                                         "Define Arithmetic Coding");
        CASE_INFO(SOFD,                                         "Differential sequential DCT (Arithmetic)");
        CASE_INFO(SOFE,                                         "Differential progressive DCT (Arithmetic)");
        CASE_INFO(SOFF,                                         "Differential lossless (sequential) (Arithmetic)");
        CASE_INFO(RST0,                                         "Restart Interval Termination 0");
        CASE_INFO(RST1,                                         "Restart Interval Termination 1");
        CASE_INFO(RST2,                                         "Restart Interval Termination 2");
        CASE_INFO(RST3,                                         "Restart Interval Termination 3");
        CASE_INFO(RST4,                                         "Restart Interval Termination 4");
        CASE_INFO(RST5,                                         "Restart Interval Termination 5");
        CASE_INFO(RST6,                                         "Restart Interval Termination 6");
        CASE_INFO(RST7,                                         "Restart Interval Termination 7");
        CASE_INFO(SOI ,                                         "Start Of Image");
        CASE_INFO(EOI ,                                         "End Of Image"); //Is EOC (End of codestream) in JPEG 2000
        CASE_INFO(SOS ,                                         "Start Of Scan");
        CASE_INFO(DQT ,                                         "Define Quantization Tables");
        CASE_INFO(DNL ,                                         "Define Number of Lines");
        CASE_INFO(DRI ,                                         "Define Restart Interval");
        CASE_INFO(DHP ,                                         "Define Hierarchical Progression");
        CASE_INFO(EXP ,                                         "Expand Reference Components");
        CASE_INFO(APP0,                                         "Application-specific marker 0");
        CASE_INFO(APP1,                                         "Application-specific marker 1");
        CASE_INFO(APP2,                                         "Application-specific marker 2");
        CASE_INFO(APP3,                                         "Application-specific marker 3");
        CASE_INFO(APP4,                                         "Application-specific marker 4");
        CASE_INFO(APP5,                                         "Application-specific marker 5");
        CASE_INFO(APP6,                                         "Application-specific marker 6");
        CASE_INFO(APP7,                                         "Application-specific marker 7");
        CASE_INFO(APP8,                                         "Application-specific marker 8");
        CASE_INFO(APP9,                                         "Application-specific marker 9");
        CASE_INFO(APPA,                                         "Application-specific marker 10");
        CASE_INFO(APPB,                                         "Application-specific marker 11");
        CASE_INFO(APPC,                                         "Application-specific marker 12");
        CASE_INFO(APPD,                                         "Application-specific marker 13");
        CASE_INFO(APPE,                                         "Application-specific marker 14");
        CASE_INFO(APPF,                                         "Application-specific marker 15");
        CASE_INFO(JPG0,                                         "JPG");
        CASE_INFO(JPG1,                                         "JPG");
        CASE_INFO(JPG2,                                         "JPG");
        CASE_INFO(JPG3,                                         "JPG");
        CASE_INFO(JPG4,                                         "JPG");
        CASE_INFO(JPG5,                                         "JPG");
        CASE_INFO(JPG6,                                         "JPG");
        CASE_INFO(JPG7,                                         "JPEG-LS, Start of frame");
        CASE_INFO(JPG8,                                         "JPEG-LS, Preset parameters");
        CASE_INFO(JPG9,                                         "JPG");
        CASE_INFO(JPGA,                                         "JPG");
        CASE_INFO(JPGB,                                         "JPG");
        CASE_INFO(JPGC,                                         "JPG");
        CASE_INFO(JPGD,                                         "JPG");
        CASE_INFO(COM ,                                         "Comment");
        default : Element_Info1("Reserved");
                  Skip_XX(Element_Size,                         "Data");
                  Data_Size = (int64u)-1;
    }

    if (Jp2k_Passes && Element_Code!=Elements::SOD)
        Jp2k_Passes->Segment((int16u)Element_Code, Buffer+Buffer_Offset, (size_t)Element_Size);
}

//***************************************************************************
// Elements
//***************************************************************************

//---------------------------------------------------------------------------
void File_Jpeg::CAP()
{
    //Parsing
    int32u Pcap;
    Get_B4(Pcap,                                                "Pcap - Parts containing extended capabilities");
    vector<int8u> Ccap_i;
    for (int i=31; i>=0; i--)
    {
        if (Pcap & (1<<i))
            Ccap_i.push_back(32-i);
    }
    for (auto Version : Ccap_i)
    {
        Element_Begin1(("ISO/IEC 15444-" + to_string(Version)).c_str());
        switch (Version)
        {
            case 15:
                {
                int8u MAGB;
                BS_Begin();
                Skip_S1(2,                                      "HTONLY HTDECLARED MIXED");
                Skip_SB(                                        "MULTIHT");
                Skip_SB(                                        "RGN");
                Skip_SB(                                        "HETEROGENEOUS");
                Skip_S1(5,                                      "Reserved");
                Skip_SB(                                        "HTIRV");
                Get_S1 (5, MAGB,                                "MAGB");
                if (!MAGB)
                    MAGB = 8;
                else if (MAGB < 20)
                    MAGB = MAGB + 8;
                else if (MAGB < 31)
                    MAGB = 4 * (MAGB - 19) + 27;
                else
                    MAGB = 74;
                Param_Info1(MAGB);
                BS_End();
                }
                break;
            default: Skip_B2(                                   "(Unknown)");
        }
        Element_End0();
    }

    Data_Common();
}

//---------------------------------------------------------------------------
#if MEDIAINFO_CONFORMANCE
void File_Jpeg::Jp2k_MainHeader_Parse()
{
    //Markers of the first tile-part header of the first codestream
    if (!Jp2k_MainHeader_IsCurrent && Jp2k_SOT_Offset!=(int64u)-1 && Element_Code!=Elements::SOT && Element_Code!=Elements::SOD) //Between the first SOT and the first SOD
        Jp2k_TilePartHeader_Markers.insert((int16u)Element_Code);

    switch (Element_Code)
    {
        case Elements::SOC :
                            Jp2k_MainHeader_Current.clear();
                            Jp2k_MainHeader_IsCurrent=true;
                            Jp2k_Codestream_Count++;
                            break;
        case Elements::SOT : //End of the main header
                            if (!Jp2k_MainHeader_IsCurrent)
                                break;
                            Jp2k_MainHeader_IsCurrent=false;
                            if (Jp2k_Codestream_Count==1 && Element_Size>=6 && Buffer_Offset>=4)
                            {
                                Jp2k_SOT_Offset=File_Offset+Buffer_Offset-4; //Marker and Lsot
                                Jp2k_SOT_Psot=BigEndian2int32u(Buffer+Buffer_Offset+2);
                                Jp2k_SOT_Header=0;
                                Jp2k_SOT_Count=1;
                            }
                            if (Jp2k_MainHeader.empty())
                                Jp2k_MainHeader=std::move(Jp2k_MainHeader_Current);
                            else
                            {
                                for (const auto& Segment : Jp2k_MainHeader_Current)
                                {
                                    const auto First=Jp2k_MainHeader.find(Segment.first);
                                    if (First==Jp2k_MainHeader.end() || First->second!=Segment.second)
                                        Jp2k_MainHeader_Differences.insert(Segment.first);
                                }
                                for (const auto& Segment : Jp2k_MainHeader)
                                    if (Jp2k_MainHeader_Current.find(Segment.first)==Jp2k_MainHeader_Current.end())
                                        Jp2k_MainHeader_Differences.insert(Segment.first);
                            }
                            break;
        case Elements::CAP :
        case Elements::SIZ :
        case Elements::COD :
        case Elements::QCD : //Only one is permitted in the main header
                            if (Jp2k_MainHeader_IsCurrent && Element_Size<=0x10000)
                            {
                                auto& Segment=Jp2k_MainHeader_Current[(int16u)Element_Code];
                                if (Segment.empty())
                                    Segment.assign((const char*)Buffer+Buffer_Offset, (size_t)Element_Size);
                            }
                            break;
        case Elements::TLM :
        case Elements::RGN :
        case Elements::POC :
        case Elements::PPM : //Only the presence is needed
                            if (Jp2k_MainHeader_IsCurrent)
                                Jp2k_MainHeader_Current[(int16u)Element_Code];
                            break;
        case Elements::COC : //Several ones are permitted in the main header
                            if (Jp2k_MainHeader_IsCurrent && Jp2k_Codestream_Count==1 && Element_Size<=0x10000)
                                Jp2k_MainHeader_COCs.emplace_back((const char*)Buffer+Buffer_Offset, (size_t)Element_Size);
                            break;
        case Elements::QCC : //Several ones are permitted in the main header
                            if (Jp2k_MainHeader_IsCurrent && Jp2k_Codestream_Count==1 && Element_Size<=0x10000)
                                Jp2k_MainHeader_QCCs.emplace_back((const char*)Buffer+Buffer_Offset, (size_t)Element_Size);
                            break;
        default             : ;
    }
}

//---------------------------------------------------------------------------
// Next tile-parts of the first codestream, from the length of each tile-part, in the bytes available from Begin
// Return false if more data is needed
bool File_Jpeg::Jp2k_TileParts_Parse(int64u Begin, bool IsEnd)
{
    const auto End=File_Offset+Buffer_Size;
    for (;;)
    {
        //Header of the tile-part
        while (Jp2k_SOT_Header)
        {
            if (Jp2k_SOT_Header+4>End)
            {
                if (!IsEnd)
                    return false;
                Jp2k_SOT_Header=0;
                break;
            }
            const auto Marker_Pointer=Buffer+(size_t)(Jp2k_SOT_Header-File_Offset);
            const auto Marker=BigEndian2int16u(Marker_Pointer);
            if (Marker==Elements::SOD || Marker<0xFF00)
            {
                Jp2k_SOT_Header=0;
                break;
            }
            Jp2k_TilePartHeader_Markers.insert(Marker);
            Jp2k_SOT_Header+=2+BigEndian2int16u(Marker_Pointer+2);
        }
        if (!Jp2k_SOT_Psot) //Last tile-part, up to the EOC marker
            break;

        //Next one
        const auto Offset=Jp2k_SOT_Offset+Jp2k_SOT_Psot;
        if (Offset<Begin)
            return true; //Not available
        if (Offset+2>End)
            return IsEnd;
        const auto SOT=Buffer+(size_t)(Offset-File_Offset);
        if (BigEndian2int16u(SOT)==Elements::EOI)
            break;
        if (Offset+12>End)
            return IsEnd;
        if (BigEndian2int16u(SOT)!=Elements::SOT || BigEndian2int16u(SOT+2)!=10)
            return true; //Not found
        Jp2k_SOT_Offset=Offset;
        Jp2k_SOT_Psot=BigEndian2int32u(SOT+6);
        Jp2k_SOT_Header=Offset+12;
        Jp2k_SOT_Count++;
    }
    Jp2k_TileParts_Count=Jp2k_SOT_Count;
    return true;
}
#endif //MEDIAINFO_CONFORMANCE

//---------------------------------------------------------------------------
void File_Jpeg::SIZ()
{
    //Parsing
    vector<int8u> BitDepths;
    int8u Subs[4][2]={}; //Horizontal and vertical subsampling of the first components
    int8u Subs_Min[2]={};
    int32u Xsiz, Ysiz, XOsiz, YOsiz;
    int16u Rsiz, Count;
    Get_B2 (Rsiz,                                               "Rsiz - Capability of the codestream");
    Get_B4 (Xsiz,                                               "Xsiz - Image size X");
    Get_B4 (Ysiz,                                               "Ysiz - Image size Y");
    Get_B4 (XOsiz,                                              "XOsiz - Image offset X");
    Get_B4 (YOsiz,                                              "YOsiz - Image offset Y");
    Skip_B4(                                                    "tileW - Size of tile W");
    Skip_B4(                                                    "tileH - Size of tile H");
    Skip_B4(                                                    "XTOsiz - Upper-left tile offset X");
    Skip_B4(                                                    "YTOsiz - Upper-left tile offset Y");
    Get_B2 (Count,                                              "Components and initialize related arrays");
    Jp2k_Components_Count=Count;
    Jp2k_COC_Count=0;
    Jp2k_COC_IsIrreversible=false;
    Jp2k_COD_Transformation=(int8u)-1;
    Jp2k_SOT_Parsed=false;
    if (Frame_Count==0 && Field_Count==0)
    {
        Jp2k_Passes.reset(new jp2k_passes);
        Jp2k_Passes_Offset=0;
    }
    for (int16u Pos=0; Pos<Count; Pos++)
    {
        Element_Begin1("Initialize related array");
        int8u BitDepth, compSubsX, compSubsY;
        BS_Begin();
        Skip_SB(                                                "Signed");
        Get_S1 (7, BitDepth,                                    "BitDepth"); Param_Info1(1+BitDepth); Element_Info1(1+BitDepth);
        BS_End();
        Get_B1 (   compSubsX,                                   "compSubsX"); Element_Info1(compSubsX);
        Get_B1 (   compSubsY,                                   "compSubsY"); Element_Info1(compSubsY);
        Element_End0();

        //Filling list of HiVi
        if (Pos<4)
        {
            Subs[Pos][0]=compSubsX;
            Subs[Pos][1]=compSubsY;
        }
        if (compSubsX && (!Subs_Min[0] || compSubsX<Subs_Min[0]))
            Subs_Min[0]=compSubsX;
        if (compSubsY && (!Subs_Min[1] || compSubsY<Subs_Min[1]))
            Subs_Min[1]=compSubsY;

        if (BitDepths.empty() || BitDepth!=BitDepths[0])
            BitDepths.push_back(BitDepth);
    }

    FILLING_BEGIN_PRECISE();
        if (Frame_Count==0 && Field_Count==0)
        {
            if (IsSub && !Interlaced && MxfContentKind<=1)
            {
                Jp2k_Field2_Start.assign(Buffer, Buffer+Buffer_Offset+(size_t)Element_Size);
                Jp2k_Field2_Offset=0;
            }

            Accept("JPEG 2000");
            Fill("JPEG 2000");

            Fill(Stream_General, 0, General_Format, "JPEG 2000");
            if (Count_Get(StreamKind_Last)==0)
                Stream_Prepare(StreamKind_Last);
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), "JPEG 2000");
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Codec), "JPEG 2000");
            Fill(StreamKind_Last, StreamPos_Last, "Format_Profile", Jpeg2000_Rsiz(Rsiz));
            if (StreamKind_Last==Stream_Image)
                Fill(Stream_Image, StreamPos_Last, Image_Codec_String, "JPEG 2000", Unlimited, true, true); //To Avoid automatic filling
            //The image is the area after the offsets in the reference grid, and each component has 1 sample per subsampling unit of this grid
            auto Samples_Get=[](int64u End, int64u Begin, int8u Sub) -> int64u {
                if (!Sub)
                    Sub=1; //Not valid
                int64u Value_End=(End+Sub-1)/Sub, Value_Begin=(Begin+Sub-1)/Sub;
                return Value_End>Value_Begin?(Value_End-Value_Begin):0;
            };
            Fill(StreamKind_Last, StreamPos_Last, StreamKind_Last==Stream_Image?(size_t)Image_Width:(size_t)Video_Width, Samples_Get(Xsiz, XOsiz, Subs_Min[0]));
            Fill(StreamKind_Last, StreamPos_Last, StreamKind_Last==Stream_Image?(size_t)Image_Height:(size_t)Video_Height, Samples_Get(Ysiz, YOsiz, Subs_Min[1])*(Interlaced?2:1)); //If image is from interlaced content, must multiply height by 2
            if (Interlaced)
                Fill(StreamKind_Last, StreamPos_Last, "ScanType", "Interlaced", Unlimited, true, true);

            if (BitDepths.size()==1)
                Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_BitDepth), 1+BitDepths[0]);

            //Chroma subsampling
            string ChromaSubsampling;
            if (Count==1)
                ChromaSubsampling="4:0:0";
            else if ((Count==3 || Count==4)
             && Subs[0][0] && Subs[0][1] && !(Subs[1][0]%Subs[0][0]) && !(Subs[1][1]%Subs[0][1]) //First component has the best definition
             && Subs[1][0]==Subs[2][0] && Subs[1][1]==Subs[2][1]
             && (Count==3 || (Subs[3][0]==Subs[0][0] && Subs[3][1]==Subs[0][1])))
            {
                int8u SubX=Subs[1][0]/Subs[0][0], SubY=Subs[1][1]/Subs[0][1];
                     if (SubX==1 && SubY==1) ChromaSubsampling="4:4:4";
                else if (SubX==1 && SubY==2) ChromaSubsampling="4:4:0";
                else if (SubX==2 && SubY==1) ChromaSubsampling="4:2:2";
                else if (SubX==2 && SubY==2) ChromaSubsampling="4:2:0";
                else if (SubX==4 && SubY==1) ChromaSubsampling="4:1:1";
                else if (SubX==4 && (SubY==2 || SubY==4)) ChromaSubsampling="4:1:0";
                if (Count==4 && !ChromaSubsampling.empty())
                    ChromaSubsampling+=":4";
            }
            if (!ChromaSubsampling.empty())
            {
                Fill(StreamKind_Last, StreamPos_Last, "ChromaSubsampling", ChromaSubsampling);

                //Not for sure
                if (ChromaSubsampling=="4:4:4" && (Retrieve_Value(StreamKind_Last, StreamPos_Last, "Format_Profile")=="D-Cinema 2k" || Retrieve_Value(StreamKind_Last, StreamPos_Last, "Format_Profile")=="D-Cinema 4k"))
                    Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "XYZ");
                else if (!IsSub)
                {
                    if (ChromaSubsampling=="4:0:0")
                        Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "Y");
                    else if (ChromaSubsampling=="4:4:4")
                        Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "RGB");
                    else if (Count==3)
                        Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "YUV");
                }
            }
        }
    FILLING_END();

    Data_Common();
}

//---------------------------------------------------------------------------
void File_Jpeg::COD()
{
    //Parsing
    int8u Style, Transformation;
    bool PrecinctUsed;
    Get_B1 (Style,                                              "Scod - Style");
        Get_Flags (Style, 0, PrecinctUsed,                      "Precinct used");
        Skip_Flags(Style, 1,                                    "Use SOP (start of packet)");
        Skip_Flags(Style, 2,                                    "Use EPH (end of packet header)");
    Skip_B1(                                                    "Progression order");
    Skip_B2(                                                    "Number of layers");
    Skip_B1(                                                    "Multiple component transform");
    Jp2k_SPcod(PrecinctUsed, Transformation);

    FILLING_BEGIN();
        if (Frame_Count==0 && Field_Count==0)
        {
            if (!Jp2k_SOT_Parsed)
                Jp2k_COD_Transformation=Transformation;
            else if (!Transformation)
                Jp2k_COC_IsIrreversible=true;
            Jp2k_Compression_Mode();
        }
    FILLING_END();

    Data_Common();
}

//---------------------------------------------------------------------------
void File_Jpeg::COC()
{
    //Parsing
    int8u Style, Transformation;
    bool PrecinctUsed;
    if (Jp2k_Components_Count<257)
        Skip_B1(                                                "Ccoc - Component index");
    else
        Skip_B2(                                                "Ccoc - Component index");
    Get_B1 (Style,                                              "Scoc - Style");
        Get_Flags (Style, 0, PrecinctUsed,                      "Precinct used");
    Jp2k_SPcod(PrecinctUsed, Transformation);

    FILLING_BEGIN();
        if (Frame_Count==0 && Field_Count==0)
        {
            if (!Jp2k_SOT_Parsed)
                Jp2k_COC_Count++;
            if (!Transformation)
                Jp2k_COC_IsIrreversible=true;
            Jp2k_Compression_Mode();
        }
    FILLING_END();

    Data_Common();
}

//---------------------------------------------------------------------------
void File_Jpeg::Jp2k_SPcod(bool PrecinctUsed, int8u& Transformation)
{
    //Parsing
    int8u Style2, Levels, DimX, DimY;
    Get_B1 (Levels,                                             "Number of decomposition levels");
    Get_B1 (DimX,                                               "Code-blocks dimensions X (2^(n+2))"); Param_Info2(1<<((DimX&0xF)+2), " pixels");
    Get_B1 (DimY,                                               "Code-blocks dimensions Y (2^(n+2))"); Param_Info2(1<<((DimY&0xF)+2), " pixels");
    Get_B1 (Style2,                                             "Style of the code-block coding passes");
        Skip_Flags(Style2, 0,                                   "Selective arithmetic coding bypass");
        Skip_Flags(Style2, 1,                                   "MQ states for all contexts");
        Skip_Flags(Style2, 2,                                   "Regular termination");
        Skip_Flags(Style2, 3,                                   "Vertically stripe-causal context formation");
        Skip_Flags(Style2, 4,                                   "Error resilience info is embedded on MQ termination");
        Skip_Flags(Style2, 5,                                   "Segmentation marker is to be inserted at the end of each normalization coding pass");
    Get_B1 (Transformation,                                     "Transformation");
    if ((DimX&0xF)+(DimY&0xF)>8) //Exponents (the 4 LSBs + 2) are up to 10 and their sum is up to 12
    {
        Trusted_IsNot("Invalid code-blocks dimensions");
        return;
    }
    if (PrecinctUsed)
    {
        BS_Begin();
        Skip_S1(4,                                              "LL sub-band height");
        Skip_S1(4,                                              "LL sub-band width");
        BS_End();
        for (int16u Pos=0; Pos<Levels; Pos++)
        {
            Element_Begin1("Decomposition level");
            BS_Begin();
            Skip_S1(4,                                          "decomposition level height");
            Skip_S1(4,                                          "decomposition level width");
            BS_End();
            Element_End0();
        }
    }
}

//---------------------------------------------------------------------------
void File_Jpeg::Jp2k_Compression_Mode()
{
    auto Transformation=Jp2k_COC_Count && Jp2k_COC_Count>=Jp2k_Components_Count?(int8u)1:Jp2k_COD_Transformation; //The COD is not used if all components have a COC
    if (Jp2k_COC_IsIrreversible)
        Transformation=0;
    switch (Transformation)
    {
        case 0x00 : Fill(StreamKind_Last, StreamPos_Last, "Compression_Mode", "Lossy", Unlimited, true, true); break; //9-7 irreversible
        case 0x01 : Fill(StreamKind_Last, StreamPos_Last, "Compression_Mode", "Lossless", Unlimited, true, true); break; //5-3 reversible
        default   : ;
    }
}

//---------------------------------------------------------------------------
static const int64u Jp2k_Data_Size_Max=64*1024*1024; //If not in a container, arbitrary

//---------------------------------------------------------------------------
// Data of the first codestream, from Begin, for what is not in its main header
// Return false if more data is needed, Needed is then the offset of the first byte which must stay in the buffer
bool File_Jpeg::Jp2k_Data_Parse(int64u Begin, int64u& Needed)
{
    const auto End=File_Offset+Buffer_Size;
    bool IsEnd;
    if (IsSub)
        IsEnd=!Packet_RemainingSize; //If in a container, the frame is expected to be in the packet
    else
        IsEnd=End>=Jp2k_Data_Size_Max || End>=(Config->File_Sizes.empty()?File_Size:Config->File_Sizes[0]);
    Needed=End;
    bool IsFinished=true;

    //Coding passes, reversible transformation is not enough for being lossless, the last ones may be removed
    if (Jp2k_Passes)
    {
        if (Jp2k_Passes_Offset<Begin)
            Jp2k_Passes_Offset=Begin;
        size_t Parsed;
        switch (Jp2k_Passes->Parse(Buffer+(size_t)(Jp2k_Passes_Offset-File_Offset), (size_t)(End-Jp2k_Passes_Offset), Parsed))
        {
            case jp2k_passes::Result_Lossy :
                Fill(StreamKind_Last, StreamPos_Last, "Compression_Mode", "Lossy", Unlimited, true, true);
                break;
            case jp2k_passes::Result_Invalid :
                Clear(StreamKind_Last, StreamPos_Last, "Compression_Mode");
                break;
            case jp2k_passes::Result_NeedMoreData :
                IsFinished=IsEnd;
                break;
            default:;
        }
        Jp2k_Passes_Offset+=Parsed;
        if (IsFinished)
            Jp2k_Passes.reset();
        else
            Needed=Jp2k_Passes_Offset;
    }

    //2nd field
    if (!Jp2k_Field2_Start.empty())
    {
        if (Jp2k_Field2_Offset<Begin)
            Jp2k_Field2_Offset=Begin;
        const auto Size=Jp2k_Field2_Start.size();
        const auto Data_End=Buffer+Buffer_Size;
        if (search(Buffer+(size_t)(Jp2k_Field2_Offset-File_Offset), Data_End, Jp2k_Field2_Start.begin(), Jp2k_Field2_Start.end())!=Data_End)
        {
            Interlaced=true;
            Fill(StreamKind_Last, StreamPos_Last, "Height", Retrieve_Value(StreamKind_Last, StreamPos_Last, "Height").To_int64u()*2, 10, true); //If image is from interlaced content, must multiply height by 2
            Fill(StreamKind_Last, StreamPos_Last, "ScanType", "Interlaced", Unlimited, true, true);
        }
        if (Interlaced || IsEnd)
            Jp2k_Field2_Start.clear();
        else
        {
            if (End-Jp2k_Field2_Offset>=Size)
                Jp2k_Field2_Offset=End-(Size-1);
            if (Needed>Jp2k_Field2_Offset)
                Needed=Jp2k_Field2_Offset;
            IsFinished=false;
        }
    }

    //Next tile-parts
    #if MEDIAINFO_CONFORMANCE
        if (Jp2k_SOT_Offset!=(int64u)-1)
        {
            if (Jp2k_TileParts_Parse(Begin, IsEnd || !IsSub || StreamKind!=Stream_Video)) //Used only for the essence of MXF
                Jp2k_SOT_Offset=(int64u)-1;
            else
            {
                if (Jp2k_SOT_Header && Needed>Jp2k_SOT_Header)
                    Needed=Jp2k_SOT_Header;
                if (Jp2k_SOT_Psot && Needed>Jp2k_SOT_Offset+Jp2k_SOT_Psot)
                    Needed=Jp2k_SOT_Offset+Jp2k_SOT_Psot;
                IsFinished=false;
            }
        }
    #endif //MEDIAINFO_CONFORMANCE

    return IsFinished;
}

//---------------------------------------------------------------------------
void File_Jpeg::QCD()
{
    //Parsing
    Skip_B1(                                                    "Sqcd - Style");
    Skip_XX(Element_Size-Element_Offset,                        "QCD data");

    Data_Common();
}

//---------------------------------------------------------------------------
void File_Jpeg::CME()
{
    //Parsing
    int16u Registration;
    Get_B2 (Registration,                                       "Registration");
    if (Registration != 1 && Element_Size >= 16) {
        int64u Probe;
        Peek_B8(Probe);
        if (Probe == 0x4372656174656420) { // "Created "
            Registration = 0x0001;
        }
    }
    switch (Registration) {
    case 0x0000: {
        Skip_XX(Element_Size - Element_Offset,                  "Comment");
        if (!CME_Text_Parsed) {
            Fill(IsSub ? StreamKind_Last : Stream_General, IsSub ? StreamPos_Last : 0, "Comment", "(Binary)");
        }
        break;
        }
    case 0x0001: {
        string Comment;
        Get_String(Element_Size - Element_Offset, Comment,      "Comment");
        Fill(IsSub ? StreamKind_Last : Stream_General, IsSub ? StreamPos_Last : 0, "Comment", Comment, true, Comment.rfind(Retrieve_Value(IsSub ? StreamKind_Last : Stream_General, IsSub ? StreamPos_Last : 0, "Comment").To_UTF8(), 0) == 0);
        break;
    }
    default: {
        Skip_XX(Element_Size - Element_Offset,                  "Comment");
        if (!CME_Text_Parsed) {
            Fill(IsSub ? StreamKind_Last : Stream_General, IsSub ? StreamPos_Last : 0, "Comment", "(Unknown)");
        }
    }
    }
    CME_Text_Parsed = true;
}

//---------------------------------------------------------------------------
void File_Jpeg::SOD()
{
    if (Jp2k_Passes && Retrieve_Value(StreamKind_Last, StreamPos_Last, "Compression_Mode")!="Lossless")
        Jp2k_Passes.reset();
    const auto Begin=File_Offset+Buffer_Offset+Element_Size;
    int64u Needed;
    Jp2k_Data_IsParsing=!Jp2k_Data_Parse(Begin, Needed);
    if (Jp2k_Data_IsParsing && !Element_CanBeInParts())
    {
        //All the data is needed
        const auto End=Config->File_Sizes.empty()?File_Size:Config->File_Sizes[0];
        Jp2k_Data_IsParsing=false;
        Buffer_MaximumSize=2*Jp2k_Data_Size_Max;
        Buffer_NeededSize=Header_Size+Element_Size+(End-Begin<Jp2k_Data_Size_Max?(End-Begin):Jp2k_Data_Size_Max);
        Element_WaitForMoreData();
        return;
    }

    SOS_SOD_Parsed=true;
    if (Data_Size != (int64u)-1) {
        Data_Size += IsSub ? (Buffer_Size + Packet_RemainingSize - (Buffer_Offset + Element_Size)) : (File_Size - (File_Offset + Buffer_Offset + Element_Size));
        if (!IsSub) {
            Data_File_Size += File_Size;
            Data_File_Size_Count++;
        }
    }
    Data_Common();
    if (!Jp2k_Data_IsParsing)
        Jp2k_Frame_End();
}

//---------------------------------------------------------------------------
void File_Jpeg::Jp2k_Frame_End()
{
    Jp2k_Data_IsParsing=false;
    Jp2k_Data_IsParsed=false;
    if (Interlaced)
    {
        Field_Count++;
        Field_Count_InThisBlock++;
    }
    if (!Interlaced || Field_Count%2==0)
    {
        Frame_Count++;
        Frame_Count_InThisBlock++;
        if (Frame_Count_NotParsedIncluded!=(int64u)-1)
            Frame_Count_NotParsedIncluded++;
        if (Status[IsFilled])
            Fill();
        if (Config->ParseSpeed<1.0)
            Finish("JPEG 2000"); //No need of more
    }
}

//---------------------------------------------------------------------------
void File_Jpeg::SOF_(int8u Encoding)
{
    //Parsing
    IsJpegLs=Encoding==55;
    vector<Jpeg_samplingfactor> SamplingFactors;
    int16u Height, Width;
    int8u  Resolution, Count;
    Get_B1 (Resolution,                                         "P - Sample precision");
    Get_B2 (Height,                                             "Y - Number of lines");
    Get_B2 (Width,                                              "X - Number of samples per line");
    Get_B1 (Count,                                              "Nf - Number of image components in frame");
    for (int8u Pos=0; Pos<Count; Pos++)
    {
        Jpeg_samplingfactor SamplingFactor;
        Element_Begin1("Component");
        Get_B1 (   SamplingFactor.Ci,                           "Ci - Component identifier"); if (SamplingFactor.Ci>Count) Element_Info1(To_Text_CC1(SamplingFactor.Ci)); else Element_Info1(SamplingFactor.Ci);
        BS_Begin();
        Get_S1 (4, SamplingFactor.Hi,                           "Hi - Horizontal sampling factor"); Element_Info1(SamplingFactor.Hi);
        Get_S1 (4, SamplingFactor.Vi,                           "Vi - Vertical sampling factor"); Element_Info1(SamplingFactor.Vi);
        BS_End();
        Skip_B1(                                                "Tqi - Quantization table destination selector");
        Element_End0();

        //Filling list of HiVi
        SamplingFactors.push_back(SamplingFactor);
    }

    FILLING_BEGIN_PRECISE();
        if (Config->File_Names_Pos <= 1 && Field_Count % 2 == 0)
        {
            Accept("JPEG");
            Fill("JPEG");

            const char* const Format=IsJpegLs?"JPEG-LS":"JPEG";
            if (Retrieve_IsEmpty(Stream_General, 0, General_Format)) {
                Fill(Stream_General, 0, General_Format, Format);
            }
            if (Count_Get(StreamKind_Last)==0)
                Stream_Prepare(StreamKind_Last);
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Format), Format, Unlimited, true, true);
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Codec), Format, Unlimited, true, true);
            if (StreamKind_Last==Stream_Image)
                Fill(Stream_Image, StreamPos_Last, Image_Codec_String, Format, Unlimited, true, true); //To Avoid automatic filling
            if (StreamKind_Last==Stream_Video && !IsJpegLs)
                Fill(Stream_Video, StreamPos_Last, Video_InternetMediaType, "video/JPEG", Unlimited, true, true);
            Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_BitDepth), Resolution);
            Fill(StreamKind_Last, StreamPos_Last, "Height", Height*(Interlaced?2:1));
            Fill(StreamKind_Last, StreamPos_Last, "Width", Width);

            switch (Encoding) {
            case 0x3:
            case 0x7:
            case 0xB:
            case 0xF:
                Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Compression_Mode), "Lossless", Unlimited, true, true);
                break;
            default:
                break;
            }

            //ColorSpace from http://docs.oracle.com/javase/1.4.2/docs/api/javax/imageio/metadata/doc-files/jpeg_metadata.html
            //TODO: if APPE_Adobe0_transform is present, indicate that K is inverted, see http://halicery.com/Image/jpeg/JPEGCMYK.html
            if (Retrieve_IsEmpty(StreamKind_Last, StreamPos_Last, "ColorSpace"))
            {
            switch (APPE_Adobe0_transform)
            {
                case 0x01 :
                            if (Count==3)
                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "YUV");
                            break;
                case 0x02 :
                            if (Count==4)
                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "YUVK");
                            break;
                default   :
                            {
                            int8u Ci[256];
                            memset(Ci, 0, 256);
                            for (int8u Pos=0; Pos<Count; Pos++)
                                Ci[SamplingFactors[Pos].Ci]++;

                            switch (Count)
                            {
                                case 1 :    Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "Y"); break;
                                case 2 :    Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "YA"); break;
                                case 3 :
                                                 if (!APP0_JFIF_Parsed && ((Ci['R']==1 && Ci['G']==1 && Ci['B']==1)                                                     //RGB
                                                                        || APPE_Adobe0_transform==0                                                                     //no transform
                                                                        || IsJpegLs))                                                                                   //no transform if not indicated
                                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "RGB");
                                            else if ((Ci['Y']==1 && ((Ci['C']==1 && Ci['c']==1)                                                                         //YCc
                                                                  || Ci['C']==2))                                                                                       //YCC
                                                  || APP0_JFIF_Parsed                                                                                                   //APP0 JFIF header present so YCC
                                                  || (SamplingFactors[0].Ci==0 && SamplingFactors[1].Ci==1 && SamplingFactors[2].Ci==2)                                 //012
                                                  || (SamplingFactors[0].Ci==1 && SamplingFactors[1].Ci==2 && SamplingFactors[2].Ci==3))                                //123
                                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "YUV");
                                            else if (APPE_Adobe0_transform==0 || APPE_Adobe0_transform==(int8u)-1)                                                      //transform set to RGB (it is a guess)
                                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "RGB");
                                            break;
                                case 4 :
                                                 if (!APP0_JFIF_Parsed && Ci['R']==1 && Ci['G']==1 && Ci['B']==1 && Ci['A']==1)                                         //RGBA
                                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "RGBA");
                                            else if ((Ci['Y']==1 && Ci['A']==1 && ((Ci['C']==1 && Ci['c']==1)                                                           //YCcA
                                                                                || Ci['C']==2))                                                                         //YCCA
                                                  || APP0_JFIF_Parsed                                                                                                   //APP0 JFIF header present so YCCA
                                                  || (SamplingFactors[0].Ci==0 && SamplingFactors[1].Ci==1 && SamplingFactors[2].Ci==2 && SamplingFactors[3].Ci==3)     //0123
                                                  || (SamplingFactors[0].Ci==1 && SamplingFactors[1].Ci==2 && SamplingFactors[2].Ci==3 && SamplingFactors[3].Ci==4))    //1234
                                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "YUVA");
                                            else if (Ci['C']==1 && Ci['M']==1 && Ci['Y']==1 && Ci['K']==1)                                                              //CMYK
                                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "CMYK");
                                            else if (APPE_Adobe0_transform==0 || APPE_Adobe0_transform==(int8u)-1)                                                      //transform set to CMYK (it is a guess)
                                                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "CMYK");
                                            break;
                                default:    ;
                            }
                            }
            }
            }

            //Chroma subsampling
            if ((SamplingFactors.size()==3 || SamplingFactors.size()==4) && SamplingFactors[1].Hi==1 && SamplingFactors[2].Hi==1 && SamplingFactors[1].Vi==1 && SamplingFactors[2].Vi==1)
            {
                string ChromaSubsampling;
                switch (SamplingFactors[0].Hi)
                {
                    case 1 :
                            switch (SamplingFactors[0].Vi)
                            {
                                case 1 : if (Retrieve_Value(StreamKind_Last, StreamPos_Last, "ColorSpace").Text_StartsWith("YUV")) ChromaSubsampling="4:4:4"; break;
                                default: ;
                            }
                            break;
                    case 2 :
                            switch (SamplingFactors[0].Vi)
                            {
                                case 1 : ChromaSubsampling="4:2:2"; break;
                                case 2 : ChromaSubsampling="4:2:0"; break;
                                default: ;
                            }
                            break;
                    case 4 :
                            switch (SamplingFactors[0].Vi)
                            {
                                case 1 : ChromaSubsampling="4:1:1"; break;
                                case 2 : ChromaSubsampling="4:1:0"; break;
                                default: ;
                            }
                            break;
                    default: ;
                }
                if (!ChromaSubsampling.empty())
                {
                    if (SamplingFactors.size()>3 && (SamplingFactors[3].Hi!=SamplingFactors[0].Hi || SamplingFactors[3].Vi!=SamplingFactors[0].Vi))
                        ChromaSubsampling+=":?";
                    Fill(StreamKind_Last, StreamPos_Last, "ChromaSubsampling", ChromaSubsampling);
                }
            }
        }
    FILLING_END();

    Data_Common();
}

//---------------------------------------------------------------------------
void File_Jpeg::JPG8()
{
    if (!IsJpegLs)
    {
        Skip_XX(Element_Size,                                   "Data");
        return;
    }

    //Parsing
    int8u ID;
    Get_B1 (ID,                                                 "ID - Parameter ID");
    if (ID==2) //Mapping table
    {
        int8u Size;
        Skip_B1(                                                "TID - Mapping table ID");
        Get_B1 (Size,                                           "Wt - Width of a table entry");
        Skip_XX(Element_Size-Element_Offset,                    "Table entries");

        FILLING_BEGIN_PRECISE();
            if (Size==3 && !Frame_Count && Field_Count%2==0 && Retrieve_Value(StreamKind_Last, StreamPos_Last, "ColorSpace")=="Y")
                Fill(StreamKind_Last, StreamPos_Last, "ColorSpace", "RGB", Unlimited, true, true); //Palette
        FILLING_END();
    }
    else
        Skip_XX(Element_Size-Element_Offset,                    "Data");
}

//---------------------------------------------------------------------------
void File_Jpeg::SOS()
{
    //The end of the primary image is checked
    if (Primary_Size && Packet_WaitForEnd())
        return;

    //Parsing
    int8u Count;
    Get_B1 (Count,                                              "Number of image components in scan");
    for (int8u Pos=0; Pos<Count; Pos++)
    {
        Skip_B1(                                                "Scan component selector");
        Skip_B1(                                                "Entropy coding table destination selector");
    }
    if (IsJpegLs)
    {
        int8u NEAR_;
        Get_B1 (NEAR_,                                          "NEAR - Near-lossless parameter");
        Skip_B1(                                                "ILV - Interleave mode");
        Skip_B1(                                                "Point transform");

        FILLING_BEGIN_PRECISE();
            if (!Frame_Count && Field_Count%2==0)
                Fill(StreamKind_Last, StreamPos_Last, Fill_Parameter(StreamKind_Last, Generic_Compression_Mode), NEAR_?"Lossy":"Lossless", Unlimited, true, true);
        FILLING_END();
    }
    else
    {
    Skip_B1(                                                    "Start of spectral or predictor selection");
    Skip_B1(                                                    "End of spectral selection");
    Skip_B1(                                                    "Successive approximation bit position");
    }

    FILLING_BEGIN_PRECISE();
    SOS_SOD_Parsed=true;
    if (Data_Size != (int64u)-1) {
        auto End = IsSub ? (Buffer_Size + Packet_RemainingSize) : (File_Size - File_Offset);
        if (Primary_Size) {
            Primary_Size -= File_Offset - Packet_Offset; //Bytes of the packet before the buffer
        }
        if (Primary_Size > Buffer_Offset + Element_Size + 2 && Primary_Size < End && Buffer[Primary_Size - 2] == 0xFF && Buffer[Primary_Size - 1] == 0xD9) {
            End = Primary_Size; //Followed by the other images of the index
        }
        Data_Size += End - (Buffer_Offset + Element_Size);
        if (!IsSub) {
            Data_File_Size += File_Size;
            Data_File_Size_Count++;
        }
    }
    Primary_Size = 0;
    Data_Common();
    if (Interlaced)
    {
        Field_Count++;
        Field_Count_InThisBlock++;
    }
    if (!Interlaced || Field_Count%2==0)
    {
        Frame_Count++;
        Frame_Count_InThisBlock++;
        if (Frame_Count_NotParsedIncluded!=(int64u)-1)
            Frame_Count_NotParsedIncluded++;
    }
    if (Status[IsFilled])
        Fill();

    if (GContainerItems_Offset) {
        if (Seek_Items_PrimaryImageType != "Primary") {
            Fill(StreamKind, Seek_Items_PrimaryStreamPos, "Type", Seek_Items_PrimaryImageType);
        }
        for (const auto& Item : Seek_Items_WithoutFirstImageOffset) {
            auto& Seek_Item = Seek_Items[GContainerItems_Offset + Item.first];
            Seek_Item.Type[1] = Item.second.Type[1];
            Seek_Item.MuxingMode[1] = Item.second.MuxingMode[1];
            Seek_Item.Mime = Item.second.Mime;
        }
        GContainerItems_Offset = 0;
        Seek_Items_PrimaryImageType.clear();
        Seek_Items_WithoutFirstImageOffset.clear();
    }

    for (auto& Item : Seek_Items) {
        if (Item.second.IsParsed) {
            continue;
        }
        Item.second.IsParsed = true;
        const int64u End = IsSub ? Buffer_Size : File_Size;
        if (Item.first < End) //Else the other image is not in the file
            Data_Size -= End - Item.first;
        Data_File_Size = 0;
        Data_File_Size_Count = 0;
        Streams_Finish_PerImage();
        while (Element_Level)
            Element_End0();
        MustSynchronize = Item.second.Mime.empty() || Item.second.Mime == "image/jpeg";
        Parsing_NonJPEG = MustSynchronize ? 0 : Item.first;
        if (!Parsing_NonJPEG) {
            Streams_Accept_PerImage(Item.second);
            for (auto& Item2 : Seek_Items) {
                if (Item2.second.DependsOnFileOffset == Item.first) {
                    Item2.second.DependsOnStreamPos = StreamPos_Last;
                }
            }
            if (Item.second.DependsOnStreamPos) {
                Fill(StreamKind_Last, StreamPos_Last, "MuxingMode_MoreInfo", "Muxed in Image #" + to_string(Item.second.DependsOnStreamPos + 1));
            }
        }
        auto WillParse = Parsing_NonJPEG || MustSynchronize;
        #if MEDIAINFO_TRACE
        if (Trace_Activated) {
            auto Element_Offset_Save = Element_Offset;
            if (!Parsing_NonJPEG) {
                Element_Offset = Item.first - (File_Offset + Buffer_Offset);
                Element_Begin1(Item.second.Mime.empty() ? "JPEG" : Item.second.Mime.c_str());
                Element_Info1(Item.second.MuxingMode[0].c_str());
                Element_Info1(Item.second.MuxingMode[1].c_str());
                Element_Info1(Item.second.Type[0].c_str());
                Element_Info1(Item.second.Type[1].c_str());
                Element_Begin0();
            }
            if (!WillParse) {
                auto Size = Item.second.Size ? Item.second.Size : (File_Size - Item.first);
                Param("(Unknown)", std::string("(") + To_Text(Size) + std::string(" bytes)"));
                Element_End0(); // TODO: fix element size info in trace
            }
            Element_Offset = Element_Offset_Save;
        }
        #endif
        if (!WillParse) {
            continue;
        }
        Seek_Items_PrimaryStreamPos = 0;
        SOS_SOD_Parsed = false;
        Synched = false;
        GoTo(Item.first);
        break;
    }

    if (Config->ParseSpeed < 1.0 && File_GoTo == (int64u)-1) {
        Finish("JPEG"); //No need of more
    }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Jpeg::APP0()
{
    //Parsing
    int32u Name;
    Get_C4(Name,                                                "Name");
    switch (Name)
    {
        case 0x41564931 : APP0_AVI1(); break; //"AVI1"
        case 0x4A464946 : APP0_JFIF(); break; //"JFIF"
        case 0x4A465858 : APP0_JFFF(); break; //"JFXX"
        default         : Skip_XX(Element_Size-Element_Offset,  "Unknown");
    }
}

//---------------------------------------------------------------------------
// From OpenDML AVI File Format Extensions
void File_Jpeg::APP0_AVI1()
{
    Element_Info1("AVI1");

    //Parsing
    bool UnknownInterlacement_IsDetected=false;
    int8u  FieldOrder=(int8u)-1;
    Get_B1 (FieldOrder,                                         "Polarity");
    if (Element_Size>=14)
    {
        int32u FieldSize, FieldSizeLessPadding;
        Skip_B1(                                                "Reserved");
        Get_B4 (FieldSize,                                      "FieldSize");
        Get_B4 (FieldSizeLessPadding,                           "FieldSizeLessPadding");

        //Coherency
        if (FieldOrder==0 && IsSub && FieldSize && FieldSize!=File_Offset+Buffer_Size+Packet_RemainingSize-Packet_Offset)
        {
            if (Packet_WaitForEnd()) //The end of the first field and the start of the second one are checked
                return;
            const auto IsMarker=[&](int64u Offset, int16u Value) //Offset is from the start of the packet, which may be no more in the buffer
            {
                Offset+=Packet_Offset;
                return Offset>=File_Offset && Offset+2<=File_Offset+Buffer_Size && CC2(Buffer+(size_t)(Offset-File_Offset))==Value;
            };
            if (FieldSizeLessPadding>1 && IsMarker(FieldSizeLessPadding-2, 0xFFD9)  //EOI
             &&                           IsMarker(FieldSize             , 0xFFD8)) //SOI
                UnknownInterlacement_IsDetected=true;
        }
    }
    Skip_XX(Element_Size-Element_Offset,                        "Unknown");

    FILLING_BEGIN();
        if (Frame_Count==0 && Field_Count==0)
        {
            Accept();

            if (UnknownInterlacement_IsDetected)
            {
                Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Interlaced");
                Interlaced=true;
            }
            else
            {
            switch (FieldOrder)
            {
                case 0x00 : Fill(Stream_Video, StreamPos_Last, Video_Interlacement, "PPF"); Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Progressive"); break;
                case 0x01 : Fill(Stream_Video, StreamPos_Last, Video_Interlacement, "TFF"); Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Interlaced"); Fill(Stream_Video, StreamPos_Last, Video_ScanOrder, "TFF"); Interlaced=true; break;
                case 0x02 : Fill(Stream_Video, StreamPos_Last, Video_Interlacement, "BFF"); Fill(Stream_Video, StreamPos_Last, Video_ScanType, "Interlaced"); Fill(Stream_Video, StreamPos_Last, Video_ScanOrder, "BFF"); Interlaced=true; break;
                default   : ;
            }
            }
        }
    FILLING_END();
}

//---------------------------------------------------------------------------
void File_Jpeg::APP0_JFIF()
{
    Element_Info1("JFIF");

    //Parsing
    Skip_B1(                                                    "Zero");
    int16u Width, Height;
    int8u  Unit, ThumbailX, ThumbailY;
    Skip_B2(                                                    "Version");
    Get_B1 (Unit,                                               "Unit"); //0=Pixels, 1=dpi, 2=dpcm
    Get_B2 (Width,                                              "Xdensity");
    Get_B2 (Height,                                             "Ydensity");
    Get_B1 (ThumbailX,                                          "Xthumbail");
    Get_B1 (ThumbailY,                                          "Ythumbail");
    Skip_XX(3*ThumbailX*ThumbailY,                              "RGB Thumbail");

    APP0_JFIF_Parsed=true;
}

//---------------------------------------------------------------------------
void File_Jpeg::APP0_JFFF()
{
    Element_Info1("JFXX");

    Skip_B1(                                                    "Zero");
    Skip_B1(                                                    "extension_code"); //0x10 Thumbnail coded using JPEG, 0x11 Thumbnail stored using 1 byte/pixel, 0x13 Thumbnail stored using 3 bytes/pixel
    if (Element_Size>Element_Offset)
        Skip_XX(Element_Size-Element_Offset,                    "extension_data");
}

//---------------------------------------------------------------------------
void File_Jpeg::APP0_JFFF_JPEG()
{
    //Parsing
    Element_Begin1("Thumbail JPEG");
        if (Element_Size>Element_Offset)
            Skip_XX(Element_Size-Element_Offset,                "Data");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Jpeg::APP0_JFFF_1B()
{
    //Parsing
    Element_Begin1("Thumbail 1 byte per pixel");
        int8u  ThumbailX, ThumbailY;
        Get_B1 (ThumbailX,                                      "Xthumbail");
        Get_B1 (ThumbailY,                                      "Ythumbail");
        Skip_XX(768,                                            "Palette");
        Skip_XX(ThumbailX*ThumbailY,                            "Thumbail");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Jpeg::APP0_JFFF_3B()
{
    //Parsing
    Element_Begin1("Thumbail 3 bytes per pixel");
        int8u  ThumbailX, ThumbailY;
        Get_B1 (ThumbailX,                                      "Xthumbail");
        Get_B1 (ThumbailY,                                      "Ythumbail");
        Skip_XX(3*ThumbailX*ThumbailY,                          "RGB Thumbail");
    Element_End0();
}

//---------------------------------------------------------------------------
void File_Jpeg::APP1()
{
    //Parsing
    if (Element_Size >= 29 && !strncmp((const char*)Buffer + Buffer_Offset, "http://ns.adobe.com/xap/1.0/", 29)) { // the char* contains a terminating \0
        Skip_String(29,                                         "Name");
        APP1_XMP();
        return;
    }
    if (Element_Size >= 35 && !strncmp((const char*)Buffer + Buffer_Offset, "http://ns.adobe.com/xmp/extension/", 35)) { // the char* contains a terminating \0
        Skip_String(35,                                         "Name");
        APP1_XMP_Extension();
        return;
    }
    if (Element_Size >= 6 && !strncmp((const char*)Buffer + Buffer_Offset, "Exif\0", 6)) { // the char* contains a second terminating \0
        Skip_String( 6,                                         "Name");
        APP1_EXIF();
        return;
    }
    Skip_XX(Element_Size - Element_Offset,                      "(Unknown)");
}

//---------------------------------------------------------------------------
void File_Jpeg::APP1_EXIF()
{
    Accept();

    Element_Info1("Exif");

    //Parsing
    #if defined(MEDIAINFO_EXIF_YES)
    auto MI = new File_Exif;
    Open_Buffer_Init(MI);
    Open_Buffer_Continue(MI);
    Open_Buffer_Finalize(MI);
    if (MI->Apple_HDR_Present && !GainMap_Apple_Exif_Present) {
        // Headroom in stops from Apple maker notes (https://developer.apple.com/documentation/appkit/applying-apple-hdr-effect-to-your-photos)
        const auto Headroom = MI->Apple_HDRHeadroom;
        const auto Gain = MI->Apple_HDRGain;
        if (Headroom < 1)
            GainMap_Apple_Exif_Headroom = Gain <= 0.01 ? (-20 * Gain + 1.8) : (-0.101 * Gain + 1.601);
        else
            GainMap_Apple_Exif_Headroom = Gain <= 0.01 ? (-70 * Gain + 3) : (-0.303 * Gain + 2.303);
        GainMap_Apple_Exif_Present = true;
    }
    Exif_Parser.reset(MI);
    #else
    Skip_UTF8(Element_Size - Element_Offset,                    "EXIF Tags");
    #endif
}

//---------------------------------------------------------------------------
void File_Jpeg::APP1_XMP()
{
    Accept();

    Element_Info1("XMP");

    //Parsing
    #if defined(MEDIAINFO_XMP_YES)
    std::unique_ptr<File_Xmp> MI_Pointer(new File_Xmp);
    auto& MI = *MI_Pointer;
    gc_items GContainerItems;
    MI.GContainerItems = &GContainerItems;
    MI.GainMap_StreamKind = StreamKind;
    MI.GainMap_Apple_Exif_Present = GainMap_Apple_Exif_Present;
    MI.GainMap_Apple_Exif_Headroom = GainMap_Apple_Exif_Headroom;
    Open_Buffer_Init(&MI);
    Open_Buffer_Continue(&MI);
    Open_Buffer_Finalize(&MI);
    MI.GContainerItems = nullptr;
    if (!GContainerItems.empty()) {
        int64u ImgOffset = 0;
        bool IsNotFirst = false;
        for (const auto& Entry : GContainerItems) {
            if (!IsNotFirst) {
                Seek_Items_PrimaryImageType = Entry.Semantic;
                IsNotFirst = true;
                continue;
            }
            auto& Seek_Item = Seek_Items_WithoutFirstImageOffset[ImgOffset];
            Seek_Item.Type[1] = Entry.Semantic;
            Seek_Item.MuxingMode[1] = "GContainer XMP";
            Seek_Item.Mime = Entry.Mime;
            Seek_Item.Size = Entry.Length;
            Seek_Item.Padding = Entry.Padding;
            ImgOffset += Entry.Length;
            ImgOffset += Entry.Padding;
        }
    }
    Merge_Tags(MI, Tags_Xmp);
    if (MI.Count_Get(StreamKind))
        GainMap_Xmp_Parser.reset(MI_Pointer.release()); // Gain map metadata, merged in the image when it is finished
    #else
        Skip_UTF8(Element_Size - Element_Offset,                "XMP metadata");
    #endif
}

//---------------------------------------------------------------------------
void File_Jpeg::APP1_XMP_Extension()
{
    Accept();

    Element_Info1("Extended XMP");

    //Parsing
    string GUID;
    int32u Size, Offset;
    Get_String(32, GUID,                                        "GUID");
    Get_B4 (Size,                                               "Full length");
    Get_B4 (Offset,                                             "Chunk offset");
    #if defined(MEDIAINFO_XMP_YES)
    auto& XmpExt = XmpExt_List[GUID];
    if (XmpExt.Parser) {
        Skip_XX(Element_Size - Element_Offset,                  "(Content already complete)");
        return;
    }
    string Chunk((const char*)Buffer + Buffer_Offset + (size_t)Element_Offset, (size_t)(Element_Size - Element_Offset));
    if (Offset == XmpExt.Content.size()) {
        XmpExt.Content += Chunk;
        for (auto Next = XmpExt.Chunks.find((int32u)XmpExt.Content.size()); Next != XmpExt.Chunks.end(); Next = XmpExt.Chunks.find((int32u)XmpExt.Content.size())) {
            XmpExt.Content += Next->second;
            XmpExt.Chunks.erase(Next);
        }
    }
    else if (Offset > XmpExt.Content.size())
        XmpExt.Chunks.emplace(Offset, std::move(Chunk)); // Chunks may be in any order
    if (XmpExt.Content.empty() || XmpExt.Content.size() < Size) {
        Skip_UTF8(Element_Size - Element_Offset,                "XMP metadata");
        return;
    }
    XmpExt.Parser.reset(new File_Xmp());
    auto& MI = *(File_Xmp*)XmpExt.Parser.get();
    Open_Buffer_Init(&MI);
    auto Element_Offset_Sav = Element_Offset;
    MI.NoTrace = true; // Handle trace here to see each chunk
    gc_items GContainerItems;
    MI.GContainerItems = &GContainerItems;
    Element_Offset = Element_Size - XmpExt.Content.size(); // Virtual start of the content, its end is the end of this chunk
    Open_Buffer_Continue(&MI, (const int8u*)XmpExt.Content.c_str(), XmpExt.Content.size(), false);
    XmpExt.Content.clear();
    XmpExt.Chunks.clear();
    MI.GContainerItems = nullptr;
    if (!GContainerItems.empty()) {
        int64u ImgOffset = 0;
        bool IsNotFirst = false;
        for (const auto& Entry : GContainerItems) {
            if (!IsNotFirst) {
                Seek_Items_PrimaryImageType = Entry.Semantic;
                IsNotFirst = true;
                continue;
            }
            auto& Seek_Item = Seek_Items_WithoutFirstImageOffset[ImgOffset];
            Seek_Item.Type[1] = Entry.Semantic;
            Seek_Item.MuxingMode[1] = "GContainer Extended XMP";
            Seek_Item.Mime = Entry.Mime;
            Seek_Item.Size = Entry.Length;
            Seek_Item.Padding = Entry.Padding;
            ImgOffset += Entry.Length;
            ImgOffset += Entry.Padding;
        }
    }
    Element_Offset = Element_Offset_Sav;
    Element_Show();
    #endif
    Skip_UTF8(Element_Size - Element_Offset,                    "XMP metadata");
    return;
}

//---------------------------------------------------------------------------
void File_Jpeg::APP2()
{
    //Parsing
    auto Begin = Buffer + Buffer_Offset;
    auto Middle = Begin;
    auto End = Begin + (size_t)Element_Size;
    while (Middle < End && *Middle) {
        ++Middle;
    }
    auto Size = (size_t)(Middle - Begin);
    if (Size != Element_Size) {
        Size++;
        Skip_Local(Size,                                        "Signature");
        switch (Size) {
        case 4:
            if (BigEndian2int32u(Buffer + Buffer_Offset) == 0x4D504600) { // "MPF"
                APP2_MPF();
                return;
            }
            break;
        case 12:
            if (!strncmp((const char*)Buffer + Buffer_Offset, "ICC_PROFILE", 12)) {
                APP2_ICC_PROFILE();
                return;
            }
            break;
        case 28:
            if (!strncmp((const char*)Buffer + Buffer_Offset, "urn:iso:std:iso:ts:21496:-1", 28)) {
                APP2_ISO21496_1();
                return;
            }
            break;
        }
        Element_Info1(string((const char*)Buffer + Buffer_Offset, Size - 1));
    }
    Skip_XX(Element_Size - Element_Offset,                      "(Unknown)");
}

//---------------------------------------------------------------------------
void File_Jpeg::APP2_ICC_PROFILE()
{
    Element_Info1("ICC profile");

    //Parsing
    #if defined(MEDIAINFO_ICC_YES)
        int8u Pos, Max;
        Get_B1 (Pos,                                            "Chunk position");
        Get_B1 (Max,                                            "Chunk max");
        Element_Begin1("ICC profile");
        if (Pos == 1) {
            Accept("JPEG");
            ICC_Parser.reset(new File_Icc());
            ((File_Icc*)ICC_Parser.get())->StreamKind = StreamKind;
            Open_Buffer_Init(ICC_Parser.get());
        }
        if (ICC_Parser) {
            ((File_Icc*)ICC_Parser.get())->Frame_Count_Max = Max;
            ((File_Icc*)ICC_Parser.get())->IsAdditional = true;
            Open_Buffer_Continue(ICC_Parser.get());
            if (Pos == Max) {
                Open_Buffer_Finalize(ICC_Parser.get());
            }
        }
        else
        {
            Skip_XX(Element_Size-Element_Offset,                "ICC profile (partial)");
        }
        Element_End0();
    #else
        Skip_XX(Element_Size-Element_Offset,                    "ICC profile");
    #endif
}

//---------------------------------------------------------------------------
void File_Jpeg::APP2_ISO21496_1()
{
    Element_Info1("ISO 21496-1 Gain map metadata for image conversion");

    //Parsing
    auto MI = new File_GainMap;
    GainMap_Parser.reset(MI);
    MI->StreamKind = StreamKind;
    Open_Buffer_Init(MI);
    Open_Buffer_Continue(MI);
    Open_Buffer_Finalize(MI);
}

//---------------------------------------------------------------------------
void File_Jpeg::APP2_MPF()
{
    Accept();

    Element_Info1("Multi-Picture Format");

    //Parsing
    #if defined(MEDIAINFO_EXIF_YES)
    mp_entries MPEntries;
    File_Exif MI;
    MI.MPEntries = &MPEntries;
    const auto Offset = File_Offset + Buffer_Offset + Element_Offset;
    Element_Begin1("Multi-Picture Format");
    Open_Buffer_Init(&MI);
    Open_Buffer_Continue(&MI);
    Open_Buffer_Finalize(&MI);
    Element_End0();
    if (!MPEntries.empty()) {
        vector<int64u> DependsOn;
        DependsOn.resize(MPEntries.size());
        size_t Pos = (size_t)-1;
        for (const auto& Entry : MPEntries) {
            ++Pos;
            if (Entry.DependentImg1EntryNo && Entry.DependentImg1EntryNo <= DependsOn .size() && !DependsOn[Entry.DependentImg1EntryNo - 1]) {
                DependsOn[Entry.DependentImg1EntryNo - 1] = Entry.ImgOffset ? (Offset + Entry.ImgOffset) : 0;
            }
            if (Entry.DependentImg2EntryNo && Entry.DependentImg2EntryNo <= DependsOn.size() && !DependsOn[Entry.DependentImg2EntryNo - 1]) {
                DependsOn[Entry.DependentImg2EntryNo - 1] = Entry.ImgOffset ? (Offset + Entry.ImgOffset) : 0;
            }
            if (!Entry.ImgOffset) {
                if (IsSub) {
                    Primary_Size = Entry.ImgSize;
                }
                string Type = Entry.Type();
                if (!Seek_Items_PrimaryStreamPos) {
                    Fill(StreamKind, 0, "Type", Type);
                }
                continue;
            }
            if (IsSub) {
                continue; //In a container, the other images are not reachable from the frame
            }
            auto& Seek_Item = Seek_Items[Offset + Entry.ImgOffset];
            Seek_Item.Type[0] = Entry.Type();
            Seek_Item.MuxingMode[0] = "MPF";
            Seek_Item.Size = Entry.ImgSize;
            Seek_Item.DependsOnStreamPos = Seek_Items_PrimaryStreamPos;
            if (DependsOn[Pos]) {
                Seek_Item.DependsOnFileOffset = DependsOn[Pos];
            }
        }
        if (MPEntries.size() > 1 && !IsSub) {
            GContainerItems_Offset = Offset + MPEntries[1].ImgOffset;
        }
    }
    Merge(MI, Stream_General, 0, 0, false);
    #else
    Skip_UTF8(Element_Size - Element_Offset,                    "Multi-Picture Format");
    #endif
}

//---------------------------------------------------------------------------
void File_Jpeg::APPB()
{
    //Parsing
    int16u Name;
    Get_C2(Name,                                                "Name");
    switch (Name)
    {
    case 0x4A50 : APPB_JPEGXT(); break; //"JP"
    default     : Skip_XX(Element_Size - Element_Offset,        "Unknown");
    }
}

//---------------------------------------------------------------------------
void File_Jpeg::APPB_JPEGXT()
{
    Accept();

    Element_Info1("JPEG XT");

    //Parsing
    int32u SequenceNumber, Name;
    int16u Instance;
    Get_B2 (Instance,                                           "Box Instance");
    Get_B4 (SequenceNumber,                                     "Packet Sequence Number");

    //Probe if likely C2PA
    Element_Offset += 4;
    Peek_B4(Name);
    Element_Offset -= 4;

    switch (Name)
    {
    case 0x6A756D62 : APPB_JPEGXT_JUMB(Instance, SequenceNumber); break; //"jumb"
    default         : Skip_XX(Element_Size - Element_Offset, "Unknown");
    }
}

//---------------------------------------------------------------------------
void File_Jpeg::APPB_JPEGXT_JUMB(int16u Instance, int32u SequenceNumber)
{
    #if defined(MEDIAINFO_C2PA_YES)
    auto Item = JpegXtExt_List.find(Instance);
    if (Item == JpegXtExt_List.end()) {
        if (SequenceNumber > 1) {
            Skip_XX(Element_Size - Element_Offset,              "(Missing start of content)");
            return;
        }
        jpegxtext JpegXtExt(new File_C2pa());
        JpegXtExt.LastSequenceNumber = SequenceNumber;
        int32u Size;
        Peek_B4(Size);
        Open_Buffer_Init(JpegXtExt.Parser.get(), Size);
        Item = JpegXtExt_List.emplace(Instance, std::move(JpegXtExt)).first;
    }
    else {
        auto TheoreticalSequenceNumber = Item->second.LastSequenceNumber + 1;
        if (SequenceNumber != TheoreticalSequenceNumber) {
            Skip_XX(Element_Size - Element_Offset,              "(Missing intermediate content)");
            return;
        }
        Item->second.LastSequenceNumber = TheoreticalSequenceNumber;
        Skip_B4(                                                "Total size repeated?");
        Skip_C4(                                                "jumb repeated?");
    }
    auto& MI = *Item->second.Parser.get();
    Open_Buffer_Continue(&MI);
    #endif
    Element_Show();
    return;
}

//---------------------------------------------------------------------------
void File_Jpeg::APPD()
{
    if (Element_Size >= 14 && !strncmp((const char*)Buffer + Buffer_Offset, "Photoshop 3.0", 14)) { // the char* contains a terminating \0
        Element_Info1("Photoshop");
        Skip_String(14,                                         "Name");

        //Parsing
        #if defined(MEDIAINFO_PSD_YES)
        auto MI = new File_Psd();
        MI->Step = File_Psd::Step_ImageResourcesBlock;
        Open_Buffer_Init(MI);
        Open_Buffer_Continue(MI);
        Open_Buffer_Finalize(MI);
        PSD_Parser.reset(MI);
        #else
        Skip_UTF8(Element_Size - Element_Offset,                "Photoshop Tags");
        #endif
    }
    else
        Skip_XX(Element_Size,                                   "(Unknown)");
}

//---------------------------------------------------------------------------
void File_Jpeg::APPE()
{
    //Parsing
    int64u Name;
    Get_C6(Name,                                                "Name");
    switch (Name)
    {
        case 0x41646F626500LL : APPE_Adobe0(); break; //"AVI1"
        default               : Skip_XX(Element_Size-Element_Offset, "Unknown");
    }
}

//---------------------------------------------------------------------------
void File_Jpeg::APPE_Adobe0()
{
    Element_Info1("Adobe");

    //Parsing
    int8u Version;
    Get_B1(Version,                                             "Version");
    if (Version==100)
    {
        int8u transform;
        Skip_B2(                                                "flags0");
        Skip_B2(                                                "flags1");
        Get_B1 (transform,                                      "transform");

        FILLING_BEGIN();
            APPE_Adobe0_transform=transform;
        FILLING_END();
    }
    else
        Skip_XX(Element_Size-Element_Offset,                    "unknown");
}

//---------------------------------------------------------------------------
void File_Jpeg::COM()
{
    //Parsing
    string Comment;
    Get_String(Element_Size - Element_Offset, Comment,          "Comment");
    auto StreamKind = IsSub ? StreamKind_Last : Stream_General;
    if (Comment.rfind("AVID", 0) == 0) {
        Fill(StreamKind, StreamPos_Last, "Encoded_Application_CompanyName", "Avid");
    }
    else {
        Fill(StreamKind, StreamPos_Last, "Comment", Text_FromAscii(Comment.c_str(), Comment.size())); // The encoding is not specified
    }
}

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
void File_Jpeg::Data_Common()
{
    Skip_XX(Element_Size - Element_Offset,                      "Data");
    if (Data_Size != (int64u)-1) {
        Data_Size += Header_Size + Element_Size;
    }
}

} //NameSpace

#endif
