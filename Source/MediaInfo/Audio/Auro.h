/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#ifndef MediaInfo_AuroH
#define MediaInfo_AuroH
//---------------------------------------------------------------------------

#include <string>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace MediaInfoLib
{

//---------------------------------------------------------------------------
/// @brief Convert Auro channel layout ID to string (e.g. 63 -> "5.1")
std::string Auro_ChannelLayoutToString(std::uint32_t layout_id);

//---------------------------------------------------------------------------
/// @brief Detect Auro-3D embedded in 24-bit little-endian PCM, given in several parts. Only the samples of the candidate blocks are kept
class Auro_Detector
{
public :
    /// @param buffer Interleaved PCM, 3 bytes per sample, little-endian
    /// @param size   Size in bytes (must be multiple of 3*channels)
    /// @param channels Number of channels (same for all parts)
    void Parse(const unsigned char* buffer, size_t size, int channels);

    /// Layout string if detected (e.g. "5.1"), empty string otherwise
    std::string Layout;

private :
    struct channel
    {
        int Run = 0; // Count of consecutive odd samples
        int Candidates_Count = 0;
        std::vector<std::pair<size_t, size_t> > Candidates; // Blocks not complete: start in Samples, size
        std::vector<std::int32_t> Samples; // From the first candidate
    };
    std::vector<channel> Channels;
    std::vector<unsigned char> Last; // Last 15 frames
};

} //NameSpace

#endif
