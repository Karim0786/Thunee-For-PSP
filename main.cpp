#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <cstdlib>
#include <ctime>
#include <cstdio>

PSP_MODULE_INFO("Thunee", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

namespace {
struct Card { int suit; int rank; };
const char* suits[] = {"Hearts", "Diamonds", "Clubs", "Spades"};
const char* ranks[] = {"J", "9", "A", "10", "K", "Q"};
Card hands[4][6];
int handCount[4];
int selected = 0;
int screen = 0;
unsigned int previous = 0;
int trumpSuit = 0;
int tricks[2] = {0, 0};
int points[2] = {0, 0};
char statusLine[100] = "Press CROSS to deal and start.";

bool pressed(unsigned int now, unsigned int key) {
    return (now & key) && !(previous & key);
}
void dealCards() {
    Card deck[24];
    int n = 0;
    for (int s = 0; s < 4; ++s)
        for (int r = 0; r < 6; ++r)
            deck[n++] = Card{s, r};

    for (int i = 23; i > 0; --i) {
        int j = rand() % (i + 1);
        Card t = deck[i]; deck[i] = deck[j]; deck[j] = t;
    }

    for (int p = 0; p < 4; ++p) handCount[p] = 0;
    n = 0;
    // Traditional 4-then-2 dealing, clockwise.
    for (int round = 0; round < 2; ++round) {
        const int amount = (round == 0) ? 4 : 2;
        for (int card = 0; card < amount; ++card)
            for (int p = 0; p < 4; ++p)
                hands[p][handCount[p]++] = deck[n++];
    }

    for (int p = 0; p < 4; ++p)
        for (int i = 0; i < 6; ++i)
            for (int j = i + 1; j < 6; ++j)
                if (hands[p][j].suit < hands[p][i].suit) {
                    Card t = hands[p][i]; hands[p][i] = hands[p][j]; hands[p][j] = t;
                }

    selected = 0;
    trumpSuit = rand() % 4;
    tricks[0] = tricks[1] = points[0] = points[1] = 0;
    screen = 1;
    std::snprintf(statusLine, sizeof(statusLine), "Trump is %s. Select a card.", suits[trumpSuit]);
}
int cardPoints(int rank) {
    // Thunee card-point values.
    const int values[6] = {30, 20, 11, 10, 3, 2};
    return values[rank];
}
int cardStrength(const Card& c, int leadSuit) {
    // J > 9 > A > 10 > K > Q; trump outranks the led suit.
    const int order[6] = {6, 5, 4, 3, 2, 1};
    if (c.suit == trumpSuit) return 100 + order[c.rank];
    if (c.suit == leadSuit) return order[c.rank];
    return 0;
}
void removeCard(int p, int i) {
    for (int j = i; j + 1 < handCount[p]; ++j) hands[p][j] = hands[p][j + 1];
    --handCount[p];
}
int aiChoice(int p, int leadSuit) {
    int choice = -1;
    bool canFollow = false;
    for (int i = 0; i < handCount[p]; ++i)
        if (hands[p][i].suit == leadSuit) canFollow = true;

    for (int i = 0; i < handCount[p]; ++i) {
        if (canFollow && hands[p][i].suit != leadSuit) continue;
        if (choice < 0 || cardStrength(hands[p][i], leadSuit) <
                          cardStrength(hands[p][choice], leadSuit))
            choice = i;
    }
    return choice < 0 ? 0 : choice;
}
void playTrick() {
    Card played[4];
    int leader = 0; // This starter edition begins each trick with the human.
    int leadSuit = hands[0][selected].suit;
    int winnerOffset = 0;
    played[0] = hands[0][selected];
    int trickPoints = cardPoints(played[0].rank);
    removeCard(0, selected);

    for (int turn = 1; turn < 4; ++turn) {
        int p = turn;
        int idx = aiChoice(p, leadSuit);
        played[turn] = hands[p][idx];
        trickPoints += cardPoints(played[turn].rank);
        removeCard(p, idx);
    }

    int best = cardStrength(played[0], leadSuit);
    for (int i = 1; i < 4; ++i) {
        int value = cardStrength(played[i], leadSuit);
        if (value > best) { best = value; winnerOffset = i; }
    }

    int team = (winnerOffset % 2 == 0) ? 0 : 1;
    tricks[team]++;
    points[team] += trickPoints;
    if (handCount[0] == 0) points[team] += 10;

    selected = 0;
    std::snprintf(statusLine, sizeof(statusLine),
                  "%s won the trick. Trick points: %d.",
                  team == 0 ? "Your team" : "Opponents", trickPoints);
    if (handCount[0] == 0) screen = 2;
}
void drawMenu() {
    pspDebugScreenClear();
    std::printf("\n\n              THUNEE FOR PSP\n");
    std::printf("       South African card game - C++ edition\n\n\n");
    std::printf("              CROSS    New hand\n");
    std::printf("              TRIANGLE Instructions\n");
    std::printf("              CIRCLE   Exit\n");
}
void drawGame() {
    pspDebugScreenClear();
    std::printf(" THUNEE                         TRUMP: %s\n\n", suits[trumpSuit]);
    std::printf(" Your team tricks: %d    Opponents: %d\n", tricks[0], tricks[1]);
    std::printf(" Your team points: %d   Opponents: %d\n\n", points[0], points[1]);
    std::printf(" OPPONENTS: 3 computer players\n\n");
    std::printf(" YOUR CARDS\n\n");
    for (int i = 0; i < handCount[0]; ++i) {
        if (i == selected) pspDebugScreenSetTextColor(0xFF00FFFF);
        else pspDebugScreenSetTextColor(0xFFFFFFFF);
        std::printf("%s%d. %s of %s\n", i == selected ? ">" : " ",
                    i + 1, ranks[hands[0][i].rank], suits[hands[0][i].suit]);
    }
    pspDebugScreenSetTextColor(0xFFFFFFFF);
    std::printf("\n%s\n\n", statusLine);
    std::printf(" LEFT/RIGHT Select   CROSS Play   CIRCLE Menu\n");
}
void drawHelp() {
    pspDebugScreenClear();
    std::printf("\n                 INSTRUCTIONS\n\n");
    std::printf("24 cards: J, 9, A, 10, K, Q in four suits.\n");
    std::printf("Six cards per player, dealt four then two.\n");
    std::printf("You partner with player 2; players 1 and 3\n");
    std::printf("are the opposing team.\n\n");
    std::printf("Follow the led suit when possible. Trump beats\n");
    std::printf("other suits. Card points: J=30, 9=20, A=11,\n");
    std::printf("10=10, K=3, Q=2. Last trick adds 10.\n\n");
    std::printf("This is an early playable framework: bidding,\n");
    std::printf("Jodi/Thunee calls and full turn order remain\n");
    std::printf("to be implemented in the next development pass.\n\n");
    std::printf("CIRCLE - Back");
}
}

int main() {
    std::srand(static_cast<unsigned int>(std::time(0)));
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    SceCtrlData pad;

    while (true) {
        sceCtrlReadBufferPositive(&pad, 1);
        unsigned int b = pad.Buttons;

        if (screen == 0) {
            if (pressed(b, PSP_CTRL_CROSS)) dealCards();
            if (pressed(b, PSP_CTRL_TRIANGLE)) screen = 3;
            if (pressed(b, PSP_CTRL_CIRCLE)) break;
            drawMenu();
        } else if (screen == 3) {
            if (pressed(b, PSP_CTRL_CIRCLE)) screen = 0;
            drawHelp();
        } else if (screen == 1) {
            if (pressed(b, PSP_CTRL_CIRCLE)) screen = 0;
            if (handCount[0] > 0 && pressed(b, PSP_CTRL_LEFT))
                selected = (selected + handCount[0] - 1) % handCount[0];
            if (handCount[0] > 0 && pressed(b, PSP_CTRL_RIGHT))
                selected = (selected + 1) % handCount[0];
            if (handCount[0] > 0 && pressed(b, PSP_CTRL_CROSS)) playTrick();
            drawGame();
        } else if (screen == 2) {
            pspDebugScreenClear();
            std::printf("\n                 HAND COMPLETE\n\n");
            std::printf(" Your team: %d points, %d tricks\n", points[0], tricks[0]);
            std::printf(" Opponents: %d points, %d tricks\n\n", points[1], tricks[1]);
            std::printf(" CROSS - New hand   CIRCLE - Main menu\n");
            if (pressed(b, PSP_CTRL_CROSS)) dealCards();
            if (pressed(b, PSP_CTRL_CIRCLE)) screen = 0;
        }

        previous = b;
        sceDisplayWaitVblankStart();
    }

    sceKernelExitGame();
    return 0;
}
