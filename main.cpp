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
int handCount[4] = {0, 0, 0, 0};
int selected = 0, screen = 0;
unsigned int previous = 0;
int trumpSuit = 0;
int tricks[2] = {0, 0}, points[2] = {0, 0};
int leader = 0, turn = 0, cardsPlayed = 0, trickPoints = 0;
Card trickCards[4];
char statusLine[120] = "Press CROSS to deal and start.";

bool pressed(unsigned int now, unsigned int key) {
    return (now & key) && !(previous & key);
}
int teamOf(int player) { return player % 2 == 0 ? 0 : 1; }

void sortHand(int player) {
    for (int i = 0; i < handCount[player]; ++i)
        for (int j = i + 1; j < handCount[player]; ++j)
            if (hands[player][j].suit < hands[player][i].suit ||
                (hands[player][j].suit == hands[player][i].suit && hands[player][j].rank < hands[player][i].rank)) {
                Card t = hands[player][i]; hands[player][i] = hands[player][j]; hands[player][j] = t;
            }
}

void dealCards() {
    Card deck[24]; int n = 0;
    for (int s = 0; s < 4; ++s)
        for (int r = 0; r < 6; ++r) deck[n++] = Card{s, r};
    for (int i = 23; i > 0; --i) {
        int j = rand() % (i + 1); Card t = deck[i]; deck[i] = deck[j]; deck[j] = t;
    }
    for (int p = 0; p < 4; ++p) handCount[p] = 0;
    n = 0;
    for (int round = 0; round < 2; ++round) {
        const int amount = round == 0 ? 4 : 2;
        for (int card = 0; card < amount; ++card)
            for (int p = 0; p < 4; ++p) hands[p][handCount[p]++] = deck[n++];
    }
    for (int p = 0; p < 4; ++p) sortHand(p);
    selected = 0; trumpSuit = rand() % 4;
    tricks[0] = tricks[1] = points[0] = points[1] = 0;
    leader = turn = 0; cardsPlayed = trickPoints = 0;
    screen = 1;
    std::snprintf(statusLine, sizeof(statusLine), "Trump: %s. You lead this hand.", suits[trumpSuit]);
}

int cardPoints(int rank) {
    const int values[6] = {30, 20, 11, 10, 3, 2};
    return values[rank];
}
int cardStrength(const Card& c, int leadSuit) {
    const int order[6] = {6, 5, 4, 3, 2, 1};
    if (c.suit == trumpSuit) return 100 + order[c.rank];
    if (c.suit == leadSuit) return order[c.rank];
    return 0;
}
void removeCard(int player, int index) {
    for (int j = index; j + 1 < handCount[player]; ++j) hands[player][j] = hands[player][j + 1];
    --handCount[player];
    if (handCount[0] == 0) selected = 0;
    else if (player == 0 && selected >= handCount[0]) selected = handCount[0] - 1;
}
bool canFollowSuit(int player, int leadSuit) {
    for (int i = 0; i < handCount[player]; ++i)
        if (hands[player][i].suit == leadSuit) return true;
    return false;
}
int aiChoice(int player, int leadSuit) {
    int choice = -1;
    bool mustFollow = cardsPlayed > 0 && canFollowSuit(player, leadSuit);
    for (int i = 0; i < handCount[player]; ++i) {
        if (mustFollow && hands[player][i].suit != leadSuit) continue;
        if (choice < 0 || cardStrength(hands[player][i], leadSuit) < cardStrength(hands[player][choice], leadSuit)) choice = i;
    }
    return choice < 0 ? 0 : choice;
}
int currentLeadSuit() { return trickCards[0].suit; }

void playCard(int player, int index) {
    if (index < 0 || index >= handCount[player]) return;
    if (cardsPlayed > 0 && canFollowSuit(player, currentLeadSuit()) && hands[player][index].suit != currentLeadSuit()) {
        std::snprintf(statusLine, sizeof(statusLine), "You must follow %s.", suits[currentLeadSuit()]);
        return;
    }
    Card chosen = hands[player][index];
    trickCards[cardsPlayed] = chosen;
    trickPoints += cardPoints(chosen.rank);
    removeCard(player, index);
    ++cardsPlayed;
    if (cardsPlayed < 4) { turn = (player + 1) % 4; return; }

    int leadSuit = trickCards[0].suit, winningOffset = 0;
    int best = cardStrength(trickCards[0], leadSuit);
    for (int i = 1; i < 4; ++i) {
        int value = cardStrength(trickCards[i], leadSuit);
        if (value > best) { best = value; winningOffset = i; }
    }
    int winner = (leader + winningOffset) % 4;
    int winningTeam = teamOf(winner);
    ++tricks[winningTeam]; points[winningTeam] += trickPoints;
    if (handCount[0] == 0) points[winningTeam] += 10;
    std::snprintf(statusLine, sizeof(statusLine), "Player %d won. %d trick points%s", winner + 1, trickPoints,
                  handCount[0] == 0 ? " (+10 last trick)." : ".");
    leader = turn = winner;
    cardsPlayed = trickPoints = 0;
    if (handCount[0] == 0) screen = 2;
}

void processComputerTurns() {
    while (screen == 1 && cardsPlayed < 4 && turn != 0) {
        int leadSuit = cardsPlayed == 0 ? -1 : currentLeadSuit();
        int index = aiChoice(turn, leadSuit);
        playCard(turn, index);
    }
}
void drawMenu() {
    pspDebugScreenClear();
    std::printf("\n\n              THUNEE FOR PSP\n       South African card game - C++ edition\n\n\n");
    std::printf("              CROSS    New hand\n              TRIANGLE Instructions\n              CIRCLE   Exit\n");
}
void drawGame() {
    pspDebugScreenClear();
    std::printf(" THUNEE                         TRUMP: %s\n\n", suits[trumpSuit]);
    std::printf(" Your team tricks: %d    Opponents: %d\n", tricks[0], tricks[1]);
    std::printf(" Your team points: %d   Opponents: %d\n\n", points[0], points[1]);
    std::printf(" PLAYERS: You (1), Partner (3), Opponents (2 & 4)\n");
    std::printf(" Trick leader: Player %d\n\n CARDS PLAYED THIS TRICK\n", leader + 1);
    for (int offset = 0; offset < cardsPlayed; ++offset) {
        int player = (leader + offset) % 4; Card c = trickCards[offset];
        std::printf(" Player %d: %s of %s\n", player + 1, ranks[c.rank], suits[c.suit]);
    }
    if (cardsPlayed == 0) std::printf(" (none yet)\n");
    std::printf("\n YOUR CARDS\n");
    for (int i = 0; i < handCount[0]; ++i) {
        pspDebugScreenSetTextColor(i == selected ? 0xFF00FFFF : 0xFFFFFFFF);
        std::printf("%s%d. %s of %s\n", i == selected ? ">" : " ", i + 1, ranks[hands[0][i].rank], suits[hands[0][i].suit]);
    }
    pspDebugScreenSetTextColor(0xFFFFFFFF);
    std::printf("\n%s\n", statusLine);
    std::printf(turn == 0 ? " LEFT/RIGHT Select   CROSS Play   CIRCLE Menu\n" : " Computers are playing...\n");
}
void drawHelp() {
    pspDebugScreenClear();
    std::printf("\n                 INSTRUCTIONS\n\n");
    std::printf("24 cards: J, 9, A, 10, K, Q in four suits.\nSix cards per player, dealt four then two.\n");
    std::printf("You and player 3 are partners; players 2 and 4\nare the opposing team.\n\n");
    std::printf("Follow suit when possible. Trump beats other\nsuits. Rank: J, 9, A, 10, K, Q.\n");
    std::printf("Card points: J=30, 9=20, A=11, 10=10, K=3, Q=2.\nThe last trick adds 10 points.\n\n");
    std::printf("The trick winner leads the next trick.\nBidding and special calls are not implemented yet.\n\nCIRCLE - Back");
}
}

int main() {
    std::srand(static_cast<unsigned int>(std::time(0)));
    pspDebugScreenInit(); sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    SceCtrlData pad;
    while (true) {
        sceCtrlReadBufferPositive(&pad, 1); unsigned int b = pad.Buttons;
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
            if (turn == 0 && handCount[0] > 0) {
                if (pressed(b, PSP_CTRL_LEFT)) selected = (selected + handCount[0] - 1) % handCount[0];
                if (pressed(b, PSP_CTRL_RIGHT)) selected = (selected + 1) % handCount[0];
                if (pressed(b, PSP_CTRL_CROSS)) playCard(0, selected);
            }
            processComputerTurns(); drawGame();
        } else if (screen == 2) {
            pspDebugScreenClear();
            std::printf("\n                 HAND COMPLETE\n\n");
            std::printf(" Your team: %d points, %d tricks\n", points[0], tricks[0]);
            std::printf(" Opponents: %d points, %d tricks\n\n", points[1], tricks[1]);
            std::printf(" CROSS - New hand   CIRCLE - Main menu\n");
            if (pressed(b, PSP_CTRL_CROSS)) dealCards();
            if (pressed(b, PSP_CTRL_CIRCLE)) screen = 0;
        }
        previous = b; sceDisplayWaitVblankStart();
    }
    sceKernelExitGame(); return 0;
}
