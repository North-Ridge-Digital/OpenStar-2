// board.cpp -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\board.cpp.
// The tsii::Board static factories of the JR backend. Each component is created once and kept
// in a global; unlike libtsii.dll there is no locking. Addresses: libtsii-jr.dll 6.11.0.1.
// Evidence: decomp_native/libtsii-jr/by_module/Board.c.

#include "stdafx.h"
#include "boardimpl.h"
#include "blenderimpl.h"
#include "switcherimpl.h"
#include "offlinedecoderimpl.h"
#include "fileplayerimpl.h"

namespace tsii {

// PDB S_GDATA32 (external linkage, not exported).
Board*          board_      = NULL;
Blender*        blender_    = NULL;
Switcher*       switcher_   = NULL;
OfflineDecoder* decoder_    = NULL;
BoardInfo*      boardInfo_  = NULL;
FilePlayer*     filePlayer_ = NULL;

// 0x1001A310. The first caller's mode wins for the life of the process.
Board* Board::open(Mode mode)
{
    if (board_ == NULL)
        board_ = new BoardImpl(mode);
    return board_;
}

// 0x1001A410. The Blender shares the board's TwcVizGst client.
Blender* Board::getBlender(Mode mode)
{
    if (blender_ == NULL)
    {
        BoardImpl* board = (BoardImpl*)Board::open(mode);
        blender_ = new BlenderImpl(mode, &board->vizGstClient);
    }
    return blender_;
}

// 0x1001A530
Switcher* Board::getSwitcher(Mode mode)
{
    if (switcher_ == NULL)
        switcher_ = new SwitcherImpl(mode, (BoardImpl*)Board::open(mode));
    return switcher_;
}

// 0x1001A650. Opens the board first (result unused).
OfflineDecoder* Board::getOfflineDecoder(Mode mode)
{
    if (decoder_ == NULL)
    {
        Board::open(mode);
        decoder_ = new OfflineDecoderImpl(mode);
    }
    return decoder_;
}

// 0x1001A760. BoardInfoImpl's constructor waits (up to 10 s) for the pipeline.
BoardInfo* Board::getBoardInfo()
{
    if (boardInfo_ == NULL)
        boardInfo_ = new BoardInfoImpl;
    return boardInfo_;
}

// 0x1001A860
FilePlayer* Board::getFilePlayer(Mode mode)
{
    if (filePlayer_ == NULL)
    {
        BoardImpl* board = (BoardImpl*)Board::open(mode);
        filePlayer_ = new FilePlayerImpl(mode, board);
    }
    return filePlayer_;
}

} // namespace tsii
