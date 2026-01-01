#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <ctype.h>

// --- Constants ---
#define MAX_CARDS 52
#define MAX_HAND_SIZE 10
#define INITIAL_BANKROLL 1000

// --- Structures ---
typedef struct {
    const char *suitName;
    const char *rankName;
    char suitSymbol; // 'H', 'D', 'C', 'S'
    char rankSymbol; // '2'-'9', 'T', 'J', 'Q', 'K', 'A'
    int value;
} Card;

// --- Globals ---
Card deck[MAX_CARDS];
int currentCardIndex = 0;
int playerMoney = INITIAL_BANKROLL;

// --- Data Arrays ---
const char *SUIT_NAMES[] = {"Hearts", "Diamonds", "Clubs", "Spades"};
const char SUIT_SYMBOLS[] = {'H', 'D', 'C', 'S'}; 

const char *RANK_NAMES[] = {"2", "3", "4", "5", "6", "7", "8", "9", "10", "Jack", "Queen", "King", "Ace"};
const char RANK_SYMBOLS[] = {'2', '3', '4', '5', '6', '7', '8', '9', 'T', 'J', 'Q', 'K', 'A'};
const int VALUES[]  = {2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 10, 10, 11};

// --- Function Prototypes ---
void initializeDeck();
void shuffleDeck();
Card dealCard();
int calculateScore(Card hand[], int numCards);
void printHandVisual(Card hand[], int numCards, int hideFirstCard);
void clearInputBuffer();
void clearScreen();

// --- Main Game ---
int main() {
    srand(time(NULL));
    initializeDeck();
    shuffleDeck();

    printf("Welcome to Visual Blackjack!\n");
    printf("You start with $%d.\n", playerMoney);

    while (playerMoney > 0) {
        // --- Betting Phase ---
        int currentBet = 0;
        while (1) {
            printf("\nBankroll: $%d. Enter bet: ", playerMoney);
            if (scanf("%d", &currentBet) != 1) {
                printf("Invalid input. ");
                clearInputBuffer();
                continue;
            }
            clearInputBuffer();

            if (currentBet > playerMoney) {
                printf("You can't bet more than you have!\n");
            } else if (currentBet <= 0) {
                printf("Minimum bet is $1.\n");
            } else {
                break;
            }
        }

        // --- Reshuffle if deck is low ---
        if (currentCardIndex > 40) {
            printf("Reshuffling the deck...\n");
            shuffleDeck();
            currentCardIndex = 0;
        }

        // --- Dealing Phase ---
        Card playerHand[MAX_HAND_SIZE];
        Card dealerHand[MAX_HAND_SIZE];
        int pCount = 0;
        int dCount = 0;

        playerHand[pCount++] = dealCard();
        dealerHand[dCount++] = dealCard();
        playerHand[pCount++] = dealCard();
        dealerHand[dCount++] = dealCard();

        int gameOver = 0;
        int playerDoubled = 0;

        // --- Player Turn ---
        while (!gameOver) {
            clearScreen();
            printf("--- Dealer's Hand ---\n");
            printHandVisual(dealerHand, dCount, 1); // Hide hole card

            printf("\n--- Your Hand (Bet: $%d) ---\n", currentBet);
            printHandVisual(playerHand, pCount, 0);

            int score = calculateScore(playerHand, pCount);
            if (score > 21) {
                printf("\n>>> BUST! (%d) <<<\n", score);
                gameOver = 1; // Player loses logic handled after loop
                break;
            }

            if (score == 21 && pCount == 2) {
                printf("\n>>> BLACKJACK! <<<\n");
                gameOver = 1; // Handled after loop
                break;
            }

            if (playerDoubled) {
                printf("You doubled down. Turn over.\n");
                break;
            }

            printf("\nOptions: (H)it, (S)tand");
            if (pCount == 2 && playerMoney >= (currentBet * 2)) {
                printf(", (D)ouble");
            }
            printf(": ");

            char choice;
            scanf(" %c", &choice);
            clearInputBuffer();
            choice = toupper(choice);

            if (choice == 'H') {
                playerHand[pCount++] = dealCard();
            } 
            else if (choice == 'S') {
                break;
            } 
            else if (choice == 'D' && pCount == 2) {
                if (playerMoney >= currentBet * 2) { // Check funds again
                    currentBet *= 2;
                    printf("Doubling bet to $%d!\n", currentBet);
                    playerHand[pCount++] = dealCard();
                    playerDoubled = 1; // Force loop exit after one card
                } else {
                    printf("Not enough money to double!\n");
                }
            }
        }

        // --- Dealer Turn ---
        int pScore = calculateScore(playerHand, pCount);
        
        // Only run dealer if player hasn't busted and isn't a natural blackjack
        // (If natural blackjack, we still need to check if dealer also has one)
        if (pScore <= 21 && !(pCount == 2 && pScore == 21)) {
            printf("\nDealer reveals hidden card...\n");
            while (calculateScore(dealerHand, dCount) < 17) {
                dealerHand[dCount++] = dealCard();
            }
        }

        // --- Final Resolution ---
        clearScreen();
        printf("--- Dealer's Final Hand ---\n");
        printHandVisual(dealerHand, dCount, 0); // Show all
        
        printf("\n--- Your Final Hand ---\n");
        printHandVisual(playerHand, pCount, 0);

        int dScore = calculateScore(dealerHand, dCount);

        printf("\nResult: ");
        if (pScore > 21) {
            printf("You BUSTED. You lose $%d.\n", currentBet);
            playerMoney -= currentBet;
        } 
        else if (pCount == 2 && pScore == 21) {
            // Check for dealer blackjack push
            if (dCount == 2 && dScore == 21) {
                printf("Push! Both have Blackjack.\n");
            } else {
                int payout = (currentBet * 3) / 2; // 3:2 payout
                printf("BLACKJACK! You win $%d!\n", payout);
                playerMoney += payout;
            }
        }
        else if (dScore > 21) {
            printf("Dealer BUSTS! You win $%d.\n", currentBet);
            playerMoney += currentBet;
        } 
        else if (pScore > dScore) {
            printf("You Win! (%d vs %d). You win $%d.\n", pScore, dScore, currentBet);
            playerMoney += currentBet;
        } 
        else if (dScore > pScore) {
            printf("Dealer Wins. (%d vs %d). You lose $%d.\n", dScore, pScore, currentBet);
            playerMoney -= currentBet;
        } 
        else {
            printf("Push (Tie at %d).\n", pScore);
        }

        if (playerMoney <= 0) {
            printf("\nPossible Bankruptcy! Game Over.\n");
            break;
        }

        printf("\nPress Enter to continue...");
        getchar(); // Wait for user
        clearScreen();
    }

    return 0;
}

// --- Visual Engine ---

void printHandVisual(Card hand[], int numCards, int hideFirstCard) {
    // We print line by line. Each card is 6 lines tall.
    // Width is 7 chars: .-----.
    
    // Line 1: Top Border
    for (int i = 0; i < numCards; i++) {
        printf(".-----.\t");
    }
    printf("\n");

    // Line 2: Rank (Top Left)
    for (int i = 0; i < numCards; i++) {
        if (i == 0 && hideFirstCard) {
            printf("|#####|\t");
        } else {
            // Print rank. If '10', it takes 2 chars, otherwise 1 char + space
            if (hand[i].rankSymbol == 'T') printf("|10   |\t");
            else printf("|%c    |\t", hand[i].rankSymbol);
        }
    }
    printf("\n");

    // Line 3: Suit (Middle)
    for (int i = 0; i < numCards; i++) {
        if (i == 0 && hideFirstCard) {
            printf("|#####|\t");
        } else {
            char s = hand[i].suitSymbol;
            // Map char to shape if possible, or just char
            // Using standard ASCII for compatibility
            if (s == 'H') printf("|  _  |\t"); // Heart-ish
            else if (s == 'D') printf("| / \\ |\t"); // Diamond-ish
            else if (s == 'C') printf("| ( ) |\t"); // Club-ish
            else if (s == 'S') printf("|  ^  |\t"); // Spade-ish
        }
    }
    printf("\n");

    // Line 4: Suit (Middle Bottom Detail)
    for (int i = 0; i < numCards; i++) {
        if (i == 0 && hideFirstCard) {
            printf("|#####|\t");
        } else {
            char s = hand[i].suitSymbol;
             if (s == 'H') printf("| ( ) |\t"); 
            else if (s == 'D') printf("| \\ / |\t"); 
            else if (s == 'C') printf("|  |  |\t"); 
            else if (s == 'S') printf("| / \\ |\t"); 
        }
    }
    printf("\n");

    // Line 5: Rank (Bottom Right)
    for (int i = 0; i < numCards; i++) {
        if (i == 0 && hideFirstCard) {
            printf("|#####|\t");
        } else {
             if (hand[i].rankSymbol == 'T') printf("|   10|\t");
            else printf("|    %c|\t", hand[i].rankSymbol);
        }
    }
    printf("\n");

    // Line 6: Bottom Border
    for (int i = 0; i < numCards; i++) {
        printf("`-----'\t");
    }
    printf("\n");
    
    // Print total score below (masked if hidden)
    if (hideFirstCard) {
        printf("Total: ???\n");
    } else {
        printf("Total: %d\n", calculateScore(hand, numCards));
    }
}

// --- Helper Functions ---

void initializeDeck() {
    int k = 0;
    for (int s = 0; s < 4; s++) {
        for (int r = 0; r < 13; r++) {
            deck[k].suitName = SUIT_NAMES[s];
            deck[k].rankName = RANK_NAMES[r];
            deck[k].suitSymbol = SUIT_SYMBOLS[s];
            deck[k].rankSymbol = RANK_SYMBOLS[r];
            deck[k].value = VALUES[r];
            k++;
        }
    }
    currentCardIndex = 0;
}

void shuffleDeck() {
    for (int i = MAX_CARDS - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Card temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
}

Card dealCard() {
    // Safety check for deck bounds
    if (currentCardIndex >= MAX_CARDS) {
        printf("Deck Empty! Reshuffling...\n");
        shuffleDeck();
        currentCardIndex = 0;
    }
    return deck[currentCardIndex++];
}

int calculateScore(Card hand[], int numCards) {
    int score = 0;
    int aceCount = 0;

    for (int i = 0; i < numCards; i++) {
        score += hand[i].value;
        if (hand[i].rankSymbol == 'A') {
            aceCount++;
        }
    }

    // Convert Aces from 11 to 1 if we Bust
    while (score > 21 && aceCount > 0) {
        score -= 10;
        aceCount--;
    }

    return score;
}

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void clearScreen() {
    // Portable-ish way to clear screen
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}
