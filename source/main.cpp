#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <array>
#include <switch.h>
#include "gameshare/host.hpp"

#define SAVE_FILE_PATH "sdmc:/buttonbreak_s2_highscore.txt"
#define CHALLENGE_SAVE_PATH "sdmc:/buttonbreak_s2_challenge.txt"
#define MAX_LOCAL_PLAYERS 8
#define CHALLENGE_DURATION_SEC 10.0

static const char* getButtonName(u64 kDown) {
    if (kDown & HidNpadButton_A) return "A Button";
    if (kDown & HidNpadButton_X) return "X Button";
    if (kDown & HidNpadButton_Y) return "Y Button";
    if (kDown & HidNpadButton_B) return "B Button";
    if (kDown & HidNpadButton_R) return "R Button";
    if (kDown & HidNpadButton_L) return "L Button";
    if (kDown & HidNpadButton_ZR) return "ZR Button";
    if (kDown & HidNpadButton_ZL) return "ZL Button";
    if (kDown & HidNpadButton_Up) return "D-Pad Up Button";
    if (kDown & HidNpadButton_Down) return "D-Pad Down Button";
    if (kDown & HidNpadButton_Left) return "D-Pad Left Button";
    if (kDown & HidNpadButton_Right) return "D-Pad Right Button";
    if (kDown & HidNpadButton_StickL) return "Left Stick Button";
    if (kDown & HidNpadButton_StickR) return "Right Stick Button";
    if (kDown & HidNpadButton_Minus) return "- Button";
    if (kDown & HidNpadButton_Plus) return "+ Button";
    if (kDown & HidNpadButton_LeftSL) return "Left SL Button";
    if (kDown & HidNpadButton_LeftSR) return "Left SR Button";
    if (kDown & HidNpadButton_RightSL) return "Right SL Button";
    if (kDown & HidNpadButton_RightSR) return "Right SR Button";
    if (kDown & HidNpadButton_HandheldLeftB) return "Handheld Left B Button";
    if (kDown & HidNpadButton_Palma) return "Poké Ball Plus Button";
    if (kDown & HidNpadButton_LagonCLeft) return "N64 C-Left Button";
    if (kDown & HidNpadButton_LagonCUp) return "N64 C-Up Button";
    if (kDown & HidNpadButton_LagonCRight) return "N64 C-Right Button";
    if (kDown & HidNpadButton_LagonCDown) return "N64 C-Down Button";
    return NULL;
}

static void printScoreLine(
    const std::array<int, MAX_LOCAL_PLAYERS>& localPresses,
    const std::array<bool, MAX_LOCAL_PLAYERS>& localConnected,
    int guestPresses,
    bool guestConnected,
    int totalPresses)
{
    bool anyExtraLocal = false;
    for (int i = 1; i < MAX_LOCAL_PLAYERS; i++) {
        if (localConnected.at(i)) {
            anyExtraLocal = true;
            break;
        }
    }

    if (!guestConnected && !anyExtraLocal) {
        printf("You mashed %d Buttons!\n", localPresses.at(0));
        return;
    }

    printf("P1: %d", localPresses.at(0));
    int printedCount = 1;
    for (int i = 1; i < MAX_LOCAL_PLAYERS; i++) {
        if (localConnected.at(i)) {
            if (printedCount == 4) {
                printf("\nP%d: %d", i + 1, localPresses.at(i));
            }
            else {
                printf(" | P%d: %d", i + 1, localPresses.at(i));
            }
            printedCount++;
        }
    }
    if (guestConnected) {
        if (printedCount == 4) {
            printf("\nGuest: %d", guestPresses);
        }
        else {
            printf(" | Guest: %d", guestPresses);
        }
    }
    printf(" | Total: %d\n", totalPresses);
}

static void sendRumbleToPlayer(
    const PadState& pad,
    const std::array<HidVibrationDeviceHandle, 2>& handlesStandard,
    const std::array<HidVibrationDeviceHandle, 1>& handleJoyLeft,
    const std::array<HidVibrationDeviceHandle, 1>& handleJoyRight,
    const std::array<HidVibrationDeviceHandle, 2>& handlesHandheld,
    const std::array<HidVibrationValue, 2>& values,
    bool isPlayerOne)
{
    u32 style = padGetStyleSet(&pad);
    if (isPlayerOne && (style & HidNpadStyleTag_NpadHandheld)) {
        hidSendVibrationValues(handlesHandheld.data(), values.data(), 2);
    }
    else if (style & HidNpadStyleTag_NpadJoyLeft) {
        hidSendVibrationValues(handleJoyLeft.data(), values.data(), 1);
    }
    else if (style & HidNpadStyleTag_NpadJoyRight) {
        hidSendVibrationValues(handleJoyRight.data(), values.data(), 1);
    }
    else {
        hidSendVibrationValues(handlesStandard.data(), values.data(), 2);
    }
}

static void triggerAllRumble(
    const std::array<PadState, MAX_LOCAL_PLAYERS>& pads,
    const std::array<bool, MAX_LOCAL_PLAYERS>& localConnected,
    const std::array<std::array<HidVibrationDeviceHandle, 2>, MAX_LOCAL_PLAYERS>& rumbleStandard,
    const std::array<std::array<HidVibrationDeviceHandle, 1>, MAX_LOCAL_PLAYERS>& rumbleJoyLeft,
    const std::array<std::array<HidVibrationDeviceHandle, 1>, MAX_LOCAL_PLAYERS>& rumbleJoyRight,
    const std::array<HidVibrationDeviceHandle, 2>& rumbleHandheld,
    const std::array<HidVibrationValue, 2>& rumbleValuesOn,
    const std::array<HidVibrationValue, 2>& rumbleValuesOff,
    u64 durationNs)
{
    for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
        if (localConnected.at(i)) {
            sendRumbleToPlayer(
                pads.at(i),
                rumbleStandard.at(i),
                rumbleJoyLeft.at(i),
                rumbleJoyRight.at(i),
                rumbleHandheld,
                rumbleValuesOn,
                i == 0);
        }
    }

    svcSleepThread(durationNs);

    for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
        if (localConnected.at(i)) {
            sendRumbleToPlayer(
                pads.at(i),
                rumbleStandard.at(i),
                rumbleJoyLeft.at(i),
                rumbleJoyRight.at(i),
                rumbleHandheld,
                rumbleValuesOff,
                i == 0);
        }
    }
}

int main(int argc, char* argv[])
{
    consoleInit(NULL);

    padConfigureInput(MAX_LOCAL_PLAYERS,
        HidNpadStyleSet_NpadStandard |
        HidNpadStyleTag_NpadHandheld |
        HidNpadStyleTag_NpadJoyLeft |
        HidNpadStyleTag_NpadJoyRight);

    std::array<PadState, MAX_LOCAL_PLAYERS> pads;
    padInitialize(&pads.at(0), HidNpadIdType_No1, HidNpadIdType_Handheld);
    for (int i = 1; i < MAX_LOCAL_PLAYERS; i++) {
        padInitialize(&pads.at(i), static_cast<HidNpadIdType>(HidNpadIdType_No1 + i));
    }

    gameshare::HostConfig gsConfig;
    gsConfig.videoMode = gameshare::VideoMode::Mirror;
    gsConfig.mirrorAudio = true;
    gsConfig.readGuestInput = true;
    gameshare::Host gsHost(gsConfig);

    std::array<int, MAX_LOCAL_PLAYERS> localPresses = { 0, 0, 0, 0, 0, 0, 0, 0 };
    std::array<bool, MAX_LOCAL_PLAYERS> wasLocalConnected = { true, false, false, false, false, false, false, false };
    int guestPresses = 0;
    int highScore = 0;
    int challengeHighScore = 0;
    uint64_t prevGuestButtons = 0;
    bool wasGuestConnected = false;

    bool challengeMode = false;
    bool challengeTimerRunning = false;
    bool challengeFinished = false;
    u64 challengeStartTick = 0;
    int lastDisplayedSecond = 10;
    bool toggleComboWasHeld = false;

    FILE* readFile = fopen(SAVE_FILE_PATH, "r");
    if (readFile != NULL) {
        fscanf(readFile, "%d", &highScore);
        fclose(readFile);
    }

    FILE* readChallenge = fopen(CHALLENGE_SAVE_PATH, "r");
    if (readChallenge != NULL) {
        fscanf(readChallenge, "%d", &challengeHighScore);
        fclose(readChallenge);
    }

    std::array<const char*, 7> bgColors = {
        "\x1b[41m\x1b[37m",
        "\x1b[42m\x1b[37m",
        "\x1b[44m\x1b[37m",
        "\x1b[46m\x1b[37m",
        "\x1b[45m\x1b[37m",
        "\x1b[48;5;208m\x1b[37m",
        "\x1b[43m\x1b[37m"
    };
    int currentColorIndex = 0;

    std::array<std::array<HidVibrationDeviceHandle, 2>, MAX_LOCAL_PLAYERS> rumbleStandard;
    std::array<std::array<HidVibrationDeviceHandle, 1>, MAX_LOCAL_PLAYERS> rumbleJoyLeft;
    std::array<std::array<HidVibrationDeviceHandle, 1>, MAX_LOCAL_PLAYERS> rumbleJoyRight;
    std::array<HidVibrationDeviceHandle, 2> rumbleHandheld;

    for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
        HidNpadIdType npadId = static_cast<HidNpadIdType>(HidNpadIdType_No1 + i);
        hidInitializeVibrationDevices(rumbleStandard.at(i).data(), 2, npadId, HidNpadStyleSet_NpadStandard);
        hidInitializeVibrationDevices(rumbleJoyLeft.at(i).data(), 1, npadId, HidNpadStyleTag_NpadJoyLeft);
        hidInitializeVibrationDevices(rumbleJoyRight.at(i).data(), 1, npadId, HidNpadStyleTag_NpadJoyRight);
    }
    hidInitializeVibrationDevices(rumbleHandheld.data(), 2, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld);

    HidVibrationValue rumbleValueOn;
    rumbleValueOn.freq_low = 160.0f;
    rumbleValueOn.amp_low = 0.35f;
    rumbleValueOn.freq_high = 320.0f;
    rumbleValueOn.amp_high = 0.35f;

    std::array<HidVibrationValue, 2> rumbleValuesOn = { rumbleValueOn, rumbleValueOn };
    std::array<HidVibrationValue, 2> rumbleValuesOff = {};
    memset(rumbleValuesOff.data(), 0, sizeof(rumbleValuesOff));

    printf("ButtonBreakSwitch 2 (v1.0.0-s2)\n");
    printf("Created by StrongEnough\n");
    printf("----------------------------\n");
    printf("High Score: %d | 10s Challenge Best: %d\n", highScore, challengeHighScore);
    printf("----------------------------\n");
    printf("Hold + and - to exit. | Hold L + R for GameShare.\n");
    printf("Hold ZL + R for Controllers. | Hold L + ZL for 10s Challenge.\n");

    while (appletMainLoop())
    {
        bool anyPressed = false;
        bool shouldExit = false;
        bool toggleComboHeldNow = false;
        std::array<bool, MAX_LOCAL_PLAYERS> localConnected = { true, false, false, false, false, false, false, false };

        for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
            padUpdate(&pads.at(i));
            u64 kDown = padGetButtonsDown(&pads.at(i));
            u64 kHeld = padGetButtons(&pads.at(i));

            if (i > 0) {
                bool connected = padIsConnected(&pads.at(i));
                localConnected.at(i) = connected;
                if (connected && !wasLocalConnected.at(i)) {
                    wasLocalConnected.at(i) = true;
                    printf("--------------------------------\nPlayer %d connected!\n", i + 1);
                }
                else if (!connected && wasLocalConnected.at(i)) {
                    wasLocalConnected.at(i) = false;
                    localPresses.at(i) = 0;
                    printf("--------------------------------\nPlayer %d disconnected.\n", i + 1);
                }
            }
            if ((kHeld & (HidNpadButton_Plus | HidNpadButton_Minus)) == (HidNpadButton_Plus | HidNpadButton_Minus)) {
                shouldExit = true;
                break;
            }
            if ((kHeld & (HidNpadButton_L | HidNpadButton_R)) == (HidNpadButton_L | HidNpadButton_R)) {
                if (gsHost.state() == gameshare::Host::State::Idle || gsHost.state() == gameshare::Host::State::Failed) {
                    printf("Starting GameShare session...\n");
                    gsHost.start();
                }
            }
            if ((kHeld & (HidNpadButton_ZL | HidNpadButton_R)) == (HidNpadButton_ZL | HidNpadButton_R)) {
                HidLaControllerSupportArg arg;
                hidLaCreateControllerSupportArg(&arg);
                arg.hdr.player_count_min = 1;
                arg.hdr.player_count_max = MAX_LOCAL_PLAYERS;
                arg.hdr.enable_single_mode = false;
                arg.hdr.enable_permit_joy_dual = true;
                hidLaShowControllerSupportForSystem(NULL, &arg, false);
            }
            if ((kHeld & (HidNpadButton_L | HidNpadButton_ZL)) == (HidNpadButton_L | HidNpadButton_ZL)) {
                toggleComboHeldNow = true;
            }
            const char* btnName = getButtonName(kDown);
            if (btnName != NULL && !challengeFinished) {
                localConnected.at(i) = true;
                localPresses.at(i)++;
                anyPressed = true;
                if (!challengeMode) {
                    printf("--------------------------------\n[P%d] You pressed the %s!\n", i + 1, btnName);
                }
            }
        }
        if (shouldExit)
            break;
        if (toggleComboHeldNow && !toggleComboWasHeld) {
            for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
                localPresses.at(i) = 0;
            }
            guestPresses = 0;
            challengeTimerRunning = false;
            challengeFinished = false;
            lastDisplayedSecond = 10;
            if (!challengeMode) {
                challengeMode = true;
                printf("\x1b[44m\x1b[37m\x1b[2J\x1b[H");
                printf("=== 10-SECOND CHALLENGE MODE ===\n");
                printf("10s Best: %d\n", challengeHighScore);
                printf("--------------------------------\n");
                printf("Press ANY button to start the 10s timer!\n");
                printf("(Hold L + ZL again to return to Normal Mode)\n");
            }
            else {
                challengeMode = false;
                currentColorIndex = 0;
                printf("\x1b[40m\x1b[37m\x1b[2J\x1b[H");
                printf("=== NORMAL MODE ===\n");
                printf("High Score: %d\n", highScore);
                printf("--------------------------------\n");
                printf("Start mashing!\n");
            }
        }
        toggleComboWasHeld = toggleComboHeldNow;
        std::string gsError = gsHost.takeError();
        if (!gsError.empty()) {
            printf("GameShare Error: %s\n", gsError.c_str());
        }
        gameshare::ControllerState guestState = gsHost.controller();
        if (guestState.connected) {
            if (!wasGuestConnected) {
                wasGuestConnected = true;
                printf("--------------------------------\nGameShare Guest joined!\n");
            }
            uint64_t gDown = guestState.buttons & ~prevGuestButtons;
            prevGuestButtons = guestState.buttons;
            const char* guestBtn = NULL;
            if (gDown & static_cast<uint64_t>(gameshare::Button::A)) guestBtn = "A";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::B)) guestBtn = "B";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::X)) guestBtn = "X";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::Y)) guestBtn = "Y";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::L)) guestBtn = "L";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::R)) guestBtn = "R";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::ZL)) guestBtn = "ZL";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::ZR)) guestBtn = "ZR";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::Up)) guestBtn = "D-Pad Up";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::Down)) guestBtn = "D-Pad Down";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::Left)) guestBtn = "D-Pad Left";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::Right)) guestBtn = "D-Pad Right";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::LeftStick)) guestBtn = "Left Stick";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::RightStick)) guestBtn = "Right Stick";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::Plus)) guestBtn = "+";
            else if (gDown & static_cast<uint64_t>(gameshare::Button::Minus)) guestBtn = "-";
            if (guestBtn != NULL && !challengeFinished) {
                guestPresses++;
                anyPressed = true;
                if (!challengeMode) {
                    printf("--------------------------------\n[Guest] Pressed %s!\n", guestBtn);
                }
            }
        }
        else {
            if (wasGuestConnected) {
                wasGuestConnected = false;
                guestPresses = 0;
                printf("--------------------------------\nGameShare Guest left.\n");
            }
            prevGuestButtons = 0;
        }
        if (challengeMode && !challengeFinished) {
            if (anyPressed && !challengeTimerRunning) {
                challengeTimerRunning = true;
                challengeStartTick = armGetSystemTick();
                printf("GO! MASH FAST!\n");
            }
            if (challengeTimerRunning) {
                u64 elapsedNs = armTicksToNs(armGetSystemTick() - challengeStartTick);
                double elapsedSec = (double)elapsedNs / 1000000000.0;
                double remainingSec = CHALLENGE_DURATION_SEC - elapsedSec;
                if (remainingSec <= 0.0) {
                    challengeTimerRunning = false;
                    challengeFinished = true;
                    int totalPresses = guestPresses;
                    int bestScore = localPresses.at(0);
                    int winnerIndex = 0;
                    for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
                        totalPresses += localPresses.at(i);
                        if (localPresses.at(i) > bestScore) {
                            bestScore = localPresses.at(i);
                            winnerIndex = i;
                        }
                    }
                    if (guestState.connected && guestPresses > bestScore) {
                        bestScore = guestPresses;
                        winnerIndex = 99;
                    }
                    bool isNewRecord = false;
                    if (totalPresses > challengeHighScore) {
                        challengeHighScore = totalPresses;
                        isNewRecord = true;
                        FILE* writeChallenge = fopen(CHALLENGE_SAVE_PATH, "w");
                        if (writeChallenge != NULL) {
                            fprintf(writeChallenge, "%d", challengeHighScore);
                            fclose(writeChallenge);
                        }
                    }
                    printf("\x1b[42m\x1b[37m\x1b[2J\x1b[H");
                    printf("========= TIME'S UP! =========\n");
                    if (isNewRecord) {
                        printf("*** NEW 10s RECORD: %d! ***\n", challengeHighScore);
                    }
                    else {
                        printf("10s Challenge Best: %d\n", challengeHighScore);
                    }
                    printf("------------------------------\n");
                    printScoreLine(localPresses, localConnected, guestPresses, guestState.connected, totalPresses);
                    printf("------------------------------\n");
                    bool multiPlayer = guestState.connected || localConnected.at(1) || localConnected.at(2) || localConnected.at(3) ||
                        localConnected.at(4) || localConnected.at(5) || localConnected.at(6) || localConnected.at(7);
                    if (multiPlayer) {
                        if (winnerIndex == 99) {
                            printf("WINNER: GameShare Guest (%d presses)!\n", bestScore);
                        }
                        else {
                            printf("WINNER: Player %d (%d presses)!\n", winnerIndex + 1, bestScore);
                        }
                    }
                    else {
                        printf("Speed: %.1f buttons/sec!\n", (double)totalPresses / CHALLENGE_DURATION_SEC);
                    }
                    printf("------------------------------\n");
                    printf("Hold L + ZL to return to Normal Mode.\n");
                    consoleUpdate(NULL);
                    triggerAllRumble(
                        pads, localConnected,
                        rumbleStandard, rumbleJoyLeft, rumbleJoyRight, rumbleHandheld,
                        rumbleValuesOn, rumbleValuesOff, 250000000ULL);
                }
                else {
                    int wholeSec = (int)remainingSec + 1;
                    if (anyPressed || wholeSec != lastDisplayedSecond) {
                        lastDisplayedSecond = wholeSec;
                        int totalPresses = guestPresses;
                        for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
                            totalPresses += localPresses.at(i);
                        }
                        printf("[%.1fs left] ", remainingSec);
                        printScoreLine(localPresses, localConnected, guestPresses, guestState.connected, totalPresses);
                    }
                }
            }
        }
        else if (!challengeMode && anyPressed) {
            int totalPresses = guestPresses;
            for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
                totalPresses += localPresses.at(i);
            }
            printScoreLine(localPresses, localConnected, guestPresses, guestState.connected, totalPresses);
            if (totalPresses > highScore) {
                highScore = totalPresses;
                FILE* writeFile = fopen(SAVE_FILE_PATH, "w");
                if (writeFile != NULL) {
                    fprintf(writeFile, "%d", highScore);
                    fclose(writeFile);
                }
            }
            if (totalPresses % 100 == 0) {
                printf("%s\x1b[2J\x1b[H", bgColors.at(currentColorIndex));
                currentColorIndex = (currentColorIndex + 1) % (int)bgColors.size();
                printf("Hold + and - to exit. | Hold L + R for GameShare. | Hold L + ZL for Challenge.\n");
                printf("--------------------------------\n");
                printf("High Score: %d\n", highScore);
                printf("--------------------------------\n");
                printScoreLine(localPresses, localConnected, guestPresses, guestState.connected, totalPresses);
                consoleUpdate(NULL);
                triggerAllRumble(
                    pads, localConnected,
                    rumbleStandard, rumbleJoyLeft, rumbleJoyRight, rumbleHandheld,
                    rumbleValuesOn, rumbleValuesOff, 120000000ULL);
            }
        }
        consoleUpdate(NULL);
    }
    gsHost.stopAndWait();
    for (int i = 0; i < MAX_LOCAL_PLAYERS; i++) {
        hidSendVibrationValues(rumbleStandard.at(i).data(), rumbleValuesOff.data(), 2);
        hidSendVibrationValues(rumbleJoyLeft.at(i).data(), rumbleValuesOff.data(), 1);
        hidSendVibrationValues(rumbleJoyRight.at(i).data(), rumbleValuesOff.data(), 1);
    }
    hidSendVibrationValues(rumbleHandheld.data(), rumbleValuesOff.data(), 2);
    printf("\x1b[0m\x1b[2J\x1b[H");
    consoleUpdate(NULL);
    if (gsHost.canUnload()) {
        consoleExit(NULL);
    }
    return 0;
}