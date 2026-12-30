/* the 68k list definition of the game's lists: white on black, the selected cell on green; the file has the resource's name */
#include <Types.h>
#include <Memory.h>
#include <QuickDraw.h>
#include <Lists.h>
#include <LowMem.h>

pascal void main(short lMessage, Boolean lSelect, register Rect *lRect, Cell lCell, register short lDataOffset,
    register short lDataLen, ListHandle lHandle)
{
    char listState, cellsState;
    FontInfo font;
    RGBColor green;
    register ListPtr list;
    register short left, top;
    register Ptr cells;

    listState = HGetState((Handle)lHandle);
    HLock((Handle)lHandle);
    list = *lHandle;
    cellsState = HGetState((Handle)list->cells);
    HLock((Handle)list->cells);
    cells = *(Handle)list->cells;

    switch (lMessage) {
        case lInitMsg:
            break;

        case lDrawMsg:
            if (!lSelect) {
                ForeColor(blackColor);
                PaintRect(lRect);
                if (lDataLen > 0) {
                    left = lRect->left + list->indent.h + 4;
                    top = lRect->top + list->indent.v;
                    GetFontInfo(&font);
                    MoveTo(left, top + font.ascent);
                    TextFace(normal);
                    if (TextWidth(cells, lDataOffset, lDataLen) > lRect->right - left)
                        TextFace(condense);
                    ForeColor(whiteColor);
                    DrawText(cells, lDataOffset, lDataLen);
                    ForeColor(blackColor);
                }
                break;
            }

        case lHiliteMsg:
            /* green is write-only: greenColor, the old brighter one, paints */
            green.red = green.blue = 0;
            green.green = 0x6666;
            LMSetHiliteMode(LMGetHiliteMode() ^ (1 << hiliteBit));
            if (lSelect)
                ForeColor(greenColor);
            else
                ForeColor(blackColor);
            PaintRect(lRect);
            ForeColor(blackColor);
            if (lDataLen > 0) {
                left = lRect->left + list->indent.h + 4;
                top = lRect->top + list->indent.v;
                GetFontInfo(&font);
                MoveTo(left, top + font.ascent);
                TextFace(normal);
                if (TextWidth(cells, lDataOffset, lDataLen) > lRect->right - left)
                    TextFace(condense);
                ForeColor(whiteColor);
                DrawText(cells, lDataOffset, lDataLen);
                ForeColor(blackColor);
            }
            break;

        case lCloseMsg:
            break;
    }

    HSetState((Handle)list->cells, cellsState);
    HSetState((Handle)lHandle, listState);
}
