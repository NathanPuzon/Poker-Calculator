#include <iostream>
#include <vector>
#include <windows.h>
#include <algorithm>
#include <random>
#include <ctime>
#include <map>
#include <set>
#include <chrono>
#include <thread>

using namespace std;

struct Card {
    string suit; // "h", "d", "c", "s"
    int value;   // 2-14
};

struct EvaluatedHand {
    int category;
    vector<int> ranks;
};

vector<string> suits = {"h", "d", "c", "s"};

vector<Card> createDeck() {
    vector<Card> deck;
    for (const auto& suit : suits) {
        for (int v = 2; v <= 14; ++v) {
            deck.push_back({suit, v});
        }
    }
    return deck;
}

void shuffleDeck(vector<Card>& deck) {
    random_device rd;
    mt19937 g(rd());
    shuffle(deck.begin(), deck.end(), g);
}

vector<Card> dealCards(vector<Card>& deck, int n) {
    vector<Card> hand(deck.end() - n, deck.end());
    deck.erase(deck.end() - n, deck.end());
    return hand;
}

string cardSuite(COLORREF color) {
    int r = GetRValue(color);
    int g = GetGValue(color);
    int b = GetBValue(color);
    if(r > 150 && g < 100 && b < 100) return "h";
    else if(g > 150 && r < 100 && b < 100) return "c";
    else if(b > 150 && r < 100 && g < 100) return "d";
    else return "s";
}

Card parseCard(string input, COLORREF color) {
    string valStr, suitStr;
    int val;
    cout << "Enter card value (2-10, j, q, k, a): ";
    cin >> valStr;
    suitStr = cardSuite(color);
    cout << suitStr << endl;

    if (valStr == "j") val = 11;
    else if (valStr == "q") val = 12;
    else if (valStr == "k") val = 13;
    else if (valStr == "a") val = 14;
    else val = stoi(valStr);

    return {suitStr, val};
}

EvaluatedHand evaluateHand(vector<Card> hand) {
    map<int, int> valueCount;
    map<string, int> suitCount;
    for (auto& card : hand) {
        valueCount[card.value]++;
        suitCount[card.suit]++;
    }

    vector<int> values;
    for (auto& card : hand) values.push_back(card.value);
    sort(values.begin(), values.end(), greater<int>());

    string flushSuit = "";
    for (auto& s : suitCount) {
        if (s.second >= 5) {
            flushSuit = s.first;
            break;
        }
    }

    vector<int> flushCards;
    if (flushSuit != "") {
        for (auto& card : hand) {
            if (card.suit == flushSuit)
                flushCards.push_back(card.value);
        }
        sort(flushCards.begin(), flushCards.end(), greater<int>());
    }

    auto hasStraight = [](vector<int> vals) {
        set<int> uniq(vals.begin(), vals.end());
        vector<int> uniqueVals(uniq.begin(), uniq.end());
        sort(uniqueVals.begin(), uniqueVals.end());

        if (uniq.count(14) && uniq.count(2) && uniq.count(3) && uniq.count(4) && uniq.count(5))
            return 5;

        for (int i = uniqueVals.size() - 1; i >= 4; --i) {
            if (uniqueVals[i] - uniqueVals[i - 4] == 4)
                return uniqueVals[i];
        }
        return 0;
    };

    int straightHigh = hasStraight(values);
    int flushStraightHigh = 0;
    if (flushCards.size() >= 5) flushStraightHigh = hasStraight(flushCards);

    if (flushStraightHigh == 14) return {10, {14}};
    if (flushStraightHigh) return {9, {flushStraightHigh}};

    for (auto& p : valueCount) {
        if (p.second == 4) {
            vector<int> kickers;
            for (auto& v : values) if (v != p.first) kickers.push_back(v);
            return {8, {p.first, kickers[0]}};
        }
    }

    int three = 0, two = 0;
    for (auto it = valueCount.rbegin(); it != valueCount.rend(); ++it) {
        if (it->second >= 3 && three == 0) three = it->first;
        else if (it->second >= 2 && two == 0) two = it->first;
    }
    if (three && two) return {7, {three, two}};

    if (flushSuit != "") return {6, {flushCards[0], flushCards[1], flushCards[2], flushCards[3], flushCards[4]}};
    if (straightHigh) return {5, {straightHigh}};

    for (auto it = valueCount.rbegin(); it != valueCount.rend(); ++it) {
        if (it->second == 3) {
            vector<int> kickers;
            for (auto& v : values) if (v != it->first) kickers.push_back(v);
            return {4, {it->first, kickers[0], kickers[1]}};
        }
    }

    vector<int> pairs;
    for (auto it = valueCount.rbegin(); it != valueCount.rend(); ++it) {
        if (it->second == 2) pairs.push_back(it->first);
    }
    if (pairs.size() >= 2) {
        sort(pairs.begin(), pairs.end(), greater<int>());
        int kicker = 0;
        for (auto& v : values) if (v != pairs[0] && v != pairs[1]) { kicker = v; break; }
        return {3, {pairs[0], pairs[1], kicker}};
    }

    for (auto it = valueCount.rbegin(); it != valueCount.rend(); ++it) {
        if (it->second == 2) {
            vector<int> kickers;
            for (auto& v : values) if (v != it->first) kickers.push_back(v);
            return {2, {it->first, kickers[0], kickers[1], kickers[2]}};
        }
    }

    return {1, {values[0], values[1], values[2], values[3], values[4]}};
}

int compareHands(const EvaluatedHand& a, const EvaluatedHand& b) {
    if (a.category > b.category) return 1;
    if (a.category < b.category) return -1;
    for (size_t i = 0; i < a.ranks.size(); ++i) {
        if (a.ranks[i] > b.ranks[i]) return 1;
        if (a.ranks[i] < b.ranks[i]) return -1;
    }
    return 0;
}

void simulate(vector<Card> knownCards, int simulations) {
    int wins = 0, losses = 0, ties = 0;

    vector<Card> knownHoleCards(knownCards.begin(), knownCards.begin() + 2);
    vector<Card> knownCommunityCards(knownCards.begin() + 2, knownCards.end());

    for (int i = 0; i < simulations; ++i) {
        vector<Card> deck = createDeck();

        for (auto& known : knownCards) {
            deck.erase(remove_if(deck.begin(), deck.end(), [&](const Card& c) { return c.suit == known.suit && c.value == known.value; }), deck.end());
        }

        shuffleDeck(deck);

        int missingCommunity = 5 - knownCommunityCards.size();
        vector<Card> community = knownCommunityCards;
        if (missingCommunity > 0) {
            vector<Card> dealt = dealCards(deck, missingCommunity);
            community.insert(community.end(), dealt.begin(), dealt.end());
        }

        vector<Card> opponentHole = dealCards(deck, 2);

        vector<Card> playerFull = knownHoleCards;
        playerFull.insert(playerFull.end(), community.begin(), community.end());
        vector<Card> opponentFull = opponentHole;
        opponentFull.insert(opponentFull.end(), community.begin(), community.end());

        EvaluatedHand pHand = evaluateHand(playerFull);
        EvaluatedHand oHand = evaluateHand(opponentFull);

        int result = compareHands(pHand, oHand);
        if (result == 1) wins++;
        else if (result == -1) losses++;
        else ties++;
    }

    double total = wins + losses + ties;
    double equity = (wins + ties * 0.5) / total * 100.0;

    cout << "\nAfter " << simulations << " simulations:\n";
    cout << "Win: " << (double)wins / total * 100 << "%\n";
    cout << "Tie: " << (double)ties / total * 100 << "%\n";
    cout << "Loss: " << (double)losses / total * 100 << "%\n";
    cout << "Your Equity: " << equity << "%\n";
}

int main() {
    using namespace this_thread;
    using namespace chrono;
    HDC hScreen = GetDC(NULL);
    sleep_for(nanoseconds(100));
    sleep_until(system_clock::now() + seconds(1));

    COLORREF pktCard1 = GetPixel(hScreen, 915, 710);
    COLORREF pktCard2 = GetPixel(hScreen, 960, 710);

    vector<Card> knownCards;
    int simulations = 10000;

    cout << "--- Texas Hold'em Bot ---\n";

    cout << "Enter your 2 hole cards:\n";
    for (int i = 0; i < 2; ++i) {
        Card c = (i == 0) ? parseCard("Hole card", pktCard1) : parseCard("Hole card", pktCard2);
        knownCards.push_back(c);
    }

    string choice;
    int communityCards = 0;

    while (communityCards < 5) {
        cout << "\nCurrent known cards: " << knownCards.size() << endl;
        simulate(knownCards, simulations);

        if (communityCards == 3) break;

        cout << "\nNext Card? (yes/no): ";
        cin >> choice;
        if (choice == "no") break;

        if (communityCards == 0) {
            COLORREF flop1 = GetPixel(hScreen, 770, 500);
            COLORREF flop2 = GetPixel(hScreen, 860, 500);
            COLORREF flop3 = GetPixel(hScreen, 960, 500);
            knownCards.push_back(parseCard("Community card", flop1));
            knownCards.push_back(parseCard("Community card", flop2));
            knownCards.push_back(parseCard("Community card", flop3));
        } else if (communityCards == 1) {
            COLORREF turn = GetPixel(hScreen, 1060, 500);
            knownCards.push_back(parseCard("Community card", turn));
        } else if (communityCards == 2) {
            COLORREF river = GetPixel(hScreen, 1160, 500);
            knownCards.push_back(parseCard("Community card", river));
        }

        communityCards++;
    }

    cout << "\nFinal simulation:";
    simulate(knownCards, simulations);

    cout << "\nGood luck!\n";
    return 0;
}
