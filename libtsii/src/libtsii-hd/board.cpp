// board.cpp -- original: i2hd\libtsii\libtsii-hd\board.cpp.
// The tsii::Board static factories of the HD backend. Each component is created once and kept
// in a global; unlike libtsii.dll there is no locking. Addresses: libtsii-hd.dll 6.11.0.1.
// Evidence: decomp_native/libtsii-hd/by_module/Board.c.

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

// 0x10015E30. The first caller's mode wins for the life of the process.
Board* Board::open(Mode mode)
{
    if (board_ == NULL)
        board_ = new BoardImpl(mode);
    return board_;
}

// 0x10015F30
Blender* Board::getBlender(Mode mode)
{
    if (blender_ == NULL)
        blender_ = new BlenderImpl(mode);
    return blender_;
}

// 0x10016030
Switcher* Board::getSwitcher(Mode mode)
{
    if (switcher_ == NULL)
        switcher_ = new SwitcherImpl(mode);
    return switcher_;
}

// 0x10016130. Opens the board first (result unused).
OfflineDecoder* Board::getOfflineDecoder(Mode mode)
{
    if (decoder_ == NULL)
    {
        Board::open(mode);
        decoder_ = new OfflineDecoderImpl(mode);
    }
    return decoder_;
}

// 0x10016240
BoardInfo* Board::getBoardInfo()
{
    if (boardInfo_ == NULL)
        boardInfo_ = new BoardInfoImpl;
    return boardInfo_;
}

// 0x100162F0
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
