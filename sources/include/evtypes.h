/* small shared types and limits */
#ifndef EVTYPES_H
#define EVTYPES_H

#include <Types.h>

#define kMaxJunkTypes       128
#define kMissionDescBase    4000
#define kBarDescBase        10000
#define kMapDoneItem        1
#define kMapPortsItem       2
#define kMapViewItem        3
#define kMapZoomOutItem     4
#define kMapZoomInItem      5
#define kMapInfoItem        6
#define kMapClearRouteItem  8
#define kOkItem             1
#define kSmallBet           1000
#define kBigBet             5000
#define kNumKeys            31
#define kPrefsKeys          36
#define kNumControls        45
#define kMaxHyperRoute      32
#define kStatusPanelWidth   144
#define kFixedOne           0x10000
#if EV_VER <= 101
#define kMaxSystemLinks     5
#else
#define kMaxSystemLinks     16
#endif

#define kEnterCharCode      0x03
#define kTabCharCode        0x09
#define kReturnCharCode     0x0D
#define kLeftArrowCharCode  0x1C
#define kRightArrowCharCode 0x1D
#define kUpArrowCharCode    0x1E
#define kDownArrowCharCode  0x1F

#define kKeyNamesID         129 /* the strings that name the keys: key code + 1 */

/* key codes */
#define kKeyC               0x00
#define kKeyV               0x01
#define kKeyB               0x03
#define kKeyQ               0x04
#define kKeyW               0x05
#define kKeyE               0x06
#define kKeyR               0x07
#define kKeyA               0x08
#define kKeyS               0x09
#define kKeyD               0x0A
#define kKeyF               0x0B
#define kKeyH               0x0C
#define kKeyG               0x0D
#define kKeyZ               0x0E
#define kKeyX               0x0F
#define kKeyEquals          0x10
#define kKeyDigit9          0x11
#define kKeyDigit7          0x12
#define kKeyMinus           0x13
#define kKeyDigit8          0x14
#define kKeyDigit0          0x15
#define kKeyRightBracket    0x16
#define kKeyO               0x17
#define kKeyY               0x18
#define kKeyT               0x19
#define kKeyDigit1          0x1A
#define kKeyDigit2          0x1B
#define kKeyDigit3          0x1C
#define kKeyDigit4          0x1D
#define kKeyDigit6          0x1E
#define kKeyDigit5          0x1F
#define kKeyK               0x20
#define kKeySemicolon       0x21
#define kKeyBackslash       0x22
#define kKeyComma           0x23
#define kKeySlash           0x24
#define kKeyN               0x25
#define kKeyM               0x26
#define kKeyPeriod          0x27
#define kKeyU               0x28
#define kKeyLeftBracket     0x29
#define kKeyI               0x2A
#define kKeyP               0x2B
#define kKeyReturn          0x2C
#define kKeyL               0x2D
#define kKeyJ               0x2E
#define kKeyQuote           0x2F
#define kKeyShift           0x30
#define kKeyCapsLock        0x31
#define kKeyOption          0x32
#define kKeyControl         0x33
#define kKeyTab             0x38
#define kKeySpace           0x39
#define kKeyGrave           0x3A
#define kKeyDelete          0x3B
#define kKeyEscape          0x3D
#define kKeyCommand         0x3F
#define kKeyPadDivide       0x43
#define kKeyPadEnter        0x44
#define kKeyPadMinus        0x46
#define kKeyPadDecimal      0x49
#define kKeyPadMultiply     0x4B
#define kKeyPadPlus         0x4D
#define kKeyPad6            0x50
#define kKeyPad7            0x51
#define kKeyPad8            0x53
#define kKeyPad9            0x54
#define kKeyPadEquals       0x59
#define kKeyPad0            0x5A
#define kKeyPad1            0x5B
#define kKeyPad2            0x5C
#define kKeyPad3            0x5D
#define kKeyPad4            0x5E
#define kKeyPad5            0x5F
#define kKeyF13             0x61
#define kKeyF14             0x63
#define kKeyF10             0x65
#define kKeyF12             0x67
#define kKeyF5              0x68
#define kKeyF6              0x69
#define kKeyF7              0x6A
#define kKeyF3              0x6B
#define kKeyF8              0x6C
#define kKeyF9              0x6D
#define kKeyF11             0x6F
#define kKeyF2              0x70
#define kKeyPageDown        0x71
#define kKeyF1              0x72
#define kKeyLeftArrow       0x73
#define kKeyRightArrow      0x74
#define kKeyDownArrow       0x75
#define kKeyUpArrow         0x76
#define kKeyPower           0x77
#define kKeyF15             0x79
#define kKeyHelp            0x7A
#define kKeyHome            0x7B
#define kKeyPageUp          0x7C
#define kKeyForwardDelete   0x7D
#define kKeyF4              0x7E
#define kKeyEnd             0x7F
#define kLastKeyCode        0x7F

/* button pictures by caption, and width where one comes in several: the raised one; + 1 is the lit one */
#define kButtonStates                   2
#define kLeave78ButtonPict              7000
#define kBuyButtonPict                  7002
#define kSellButtonPict                 7004
#define kBuyShipButtonPict              7006
#define kLeave121ButtonPict             7008
#define kDone121ButtonPict              7010
#define kDone78ButtonPict               7012
#define kLeave200ButtonPict             7014
#define kRefuelShipButtonPict           7016
#define kCommodityExchangeButtonPict    7018
#define kOutfitShipButtonPict           7020
#define kVisitShipyardButtonPict        7022
#define kMinusButtonPict                7024
#define kPlusButtonPict                 7026
#define kUpArrowButtonPict              7028
#define kDownArrowButtonPict            7030
#define kMissionComputerButtonPict      7032
#define kEndCommunicationButtonPict     7034
#define kGreetingsButtonPict            7036
#define kGeneralButtonPict              7038
#define kRequestAssistanceButtonPict    7040
#define kOfferBribeButtonPict           7042
#define kCargo121ButtonPict             7044
#define kExtrasButtonPict               7046
#define kBegForMercyButtonPict          7048
#define kAcceptMissionButtonPict        7050
#define kCancel78ButtonPict             7052
#define kOkayButtonPict                 7054
#define kAcceptPaymentButtonPict        7056
#define kDemandMoreButtonPict           7058
#define kAcceptPriceButtonPict          7060
#define kLowerPriceButtonPict           7062
#define kHireEscortButtonPict           7064
#define kRequisitionEscortButtonPict    7066
#define kReleaseFromServitudeButtonPict 7068
#define kSelectButtonPict               7072
#define kCancel121ButtonPict            7074
#define kAbortButtonPict                7076
#define kCargo61ButtonPict              7078
#define kCreditsButtonPict              7080
#define kAmmoButtonPict                 7082
#define kDemandTributeButtonPict        7084
#define kFuelButtonPict                 7086
#define kCaptureShipButtonPict          7088
#define kSpaceportBarButtonPict         7090
#define kAbortMissionButtonPict         7092
#define kGambleButtonPict               7094
#define kWatchHoloVidButtonPict         7096
#define kHireAnEscortButtonPict         7100
#define kBackRoomButtonPict             7102
#define kBet1000ButtonPict              7104
#define kBet5000ButtonPict              7106
#define kYesButtonPict                  7108
#define kNoButtonPict                   7110
#define kUseAsEscortButtonPict          7112
#define kUseAsMyShipButtonPict          7114
#define kInfoButtonPict                 7116
#define kClearRouteButtonPict           7118

#pragma options align=mac68k

typedef struct GamePrefs {
    Boolean introMusic;
    Boolean voicesOn;
#if EV_VER > 101
    Boolean highDetail;
#endif
    short soundVolume;
} GamePrefs;

#pragma options align=reset

#define kFullCircle         360
#define kHalfCircle         180
#define kMidVolume          128         /* sound volume and pan, half of 255 */
#define kDeadMark           (-32000)    /* shield, life or timer set far below zero: dead */
#define kLowestValue        (-32767)
#define kNoSystemGovt       (-32000)    /* an unused system's govt is kLowestValue */
#define kDefaultLoopID      30001       /* the intro's looped sound pair */
#define kDialogTextSize     9           /* geneva 9, the size of every dialog and list text */
#define kStr255TextMax      254
#define kMessageNameMax     63
#define kShipNameMax        64
#define kShortMax           32767
#define kMaxCredits         0x5FFFFFFF  /* the cap on the player's money */
#define kHeadingFrames      36          /* rotation frames of a ship, weapon or box sprite */
#define kHeadingStep        10          /* degrees between two of them */
#define kMissionSpawnDelay  70          /* a mission ship appears after Rand(70) + 70 ticks */

/* keyMap's index: the controls */
#define kCtlNextWeapon      0
#define kCtlClearWeapon     1
#define kCtlFirePrimary     2
#define kCtlFireSecondary   3
#define kCtlHail            4
#define kCtlLand            5
#define kCtlSkipMessage     6
#define kCtlFaceTarget      7
#define kCtlNavOff          8
#define kCtlMap             9
#define kCtlNextTarget      10
#define kCtlNearestTarget   11
#define kCtlNavHyperspace   12
#define kCtlNextLink        13
#define kCtlJump            14
#define kCtlJettison        15
#define kCtlBoard           16
#define kCtlEscortAttack    17
#define kCtlEscortRecall    18
#define kCtlEscortHold      19
#define kCtlEject           20
#define kCtlSelfDestruct    21
#define kCtlTurnLeft        22
#define kCtlTurnRight       23
#define kCtlThrust          24
#define kCtlReverse         25
#define kCtlAbortGame       26
#define kCtlAfterburner     27
#define kCtlPlayerInfo      28
#define kCtlNavDefault      29  /* four keys, one per navDefault slot of the system */
#define kCtlSpawnPerson     33  /* 33 to 42 are the developer's: spawn, kill, cheat */
#define kCtlDropTarget      34
#define kCtlResetPlayer     35
#define kCtlWreckTarget     36
#define kCtlKillTarget      37
#define kCtlRefillAmmo      38
#define kCtlAdjustCredits   39
#define kCtlShowMemory      40
#define kCtlNextShipType    41
#define kCtlPrevShipType    42
#define kCtlMissions        43
#define kCtlCloak           44

/* newKeyPrefs' index: the controls in the order of the key dialog */
#define kPrefThrust         0
#define kPrefReverse        1
#define kPrefTurnRight      2
#define kPrefTurnLeft       3
#define kPrefAfterburner    4
#define kPrefFaceTarget     5
#define kPrefNavHyperspace  6
#define kPrefNextLink       7
#define kPrefJump           8
#define kPrefNavOff         9
#define kPrefEscortAttack   10
#define kPrefEscortRecall   11
#define kPrefEscortHold     12
#define kPrefFirePrimary    13
#define kPrefFireSecondary  14
#define kPrefNextWeapon     15
#define kPrefClearWeapon    16
#define kPrefNextTarget     17
#define kPrefNearestTarget  18
#define kPrefAbortGame      19
#define kPrefSkipMessage    20
#define kPrefHail           21
#define kPrefLand           22
#define kPrefJettison       23
#define kPrefBoard          24
#define kPrefEject          25
#define kPrefSelfDestruct   26
#define kPrefMap            27
#define kPrefPlayerInfo     28
#define kPrefMissions       29
#define kPrefCloak          30

/* did GetNewDialog give a window? BUG: up to 1.0.1 nobody asked */
#if EV_VER <= 101
#define GotDialog(dialog) true
#else
#define GotDialog(dialog) (dialog)
#endif

#endif
