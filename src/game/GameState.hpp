#pragma once
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

enum class CardType : uint8_t {
  Duke = 0,
  Assassin,
  Captain,
  Ambassador,
  Contessa,
  COUNT
};

struct Card {
  CardType type = CardType::Duke;
  bool alive = true;
};

struct Player {
  std::array<Card, 2> cards{};
  int coins = 2;
  bool alive = true;
};

enum class Phase : uint8_t {
  TurnStart = 0,
  WaitingAction,
  WaitingBlock,
  WaitingChallenge,
  RevealCard,
  Resolving,
  ExchangeSelection,
  GameOver
};

enum class ActionType : uint8_t {
  Income = 0,
  ForeignAid,
  Coup,
  Tax,
  Assassinate,
  Steal,
  Exchange
};

struct PendingAction {
  ActionType type = ActionType::Income;
  int actor = -1;
  int target = -1;
  bool blocked = false;
  int blocker = -1;
  bool challenged = false;
  int challenger = -1;
  bool challengeToBlock = false;
  CardType blockingCardClaimed = CardType::COUNT;
};

struct GameState {
  std::vector<Player> players;
  int current = 0;
  int local = 0;
  Phase phase = Phase::TurnStart;

  uint32_t seed = 0x12345678u;

  std::vector<CardType> deck;

  PendingAction pending{};
  int waitingForPlayer = -1;
  int revealedPlayer = -1;
  int revealedCardIndex = -1;

  float revealTimer = 0.0f;
  const float revealDuration = 5.0f;
  CardType lastRevealedCard = CardType::COUNT;

  std::vector<std::string> history;
};

void initNewGame(GameState &s, int numPlayers, uint32_t seed,
                 int localPlayer = 0);

void initDeck(GameState &s);
void shuffleDeck(GameState &s);
CardType drawCard(GameState &s);
void returnCard(GameState &s, CardType card);

bool isPlayerAlive(const GameState &s, int idx);
int aliveCount(const GameState &s);
int nextAlivePlayer(const GameState &s, int fromIdx);

void advanceTurn(GameState &s);

bool loseInfluence(GameState &s, int playerIdx, int cardIndex);

bool applyAction(GameState &s, ActionType a, int actorIdx);

bool applyCoup(GameState &s, int actorIdx, int targetIdx);

void botPlayTurn(GameState &s);
void botHandleRevealCard(GameState &s);

bool startAction(GameState &s, ActionType a, int actorIdx, int targetIdx = -1);
bool blockAction(GameState &s, int blockerIdx, CardType blockingCard);
bool challengeAction(GameState &s, int challengerIdx);
bool challengeBlock(GameState &s, int challengerIdx);
bool resolveAction(GameState &s);
void nextPhase(GameState &s);

std::vector<CardType> getBlockingCards(ActionType a);

bool canBlock(const GameState &s, int playerIdx);
bool canChallenge(const GameState &s, int playerIdx);
std::vector<int> getValidBlockers(const GameState &s);
std::vector<int> getValidChallengers(const GameState &s);

bool resolveChallenge(GameState &s, bool challengerWon);
bool applyActionEffect(GameState &s);

void pushHistory(GameState &s, const std::string &msg);

std::string_view cardTypeName(CardType t);
std::string_view actionName(ActionType a);
std::string_view phaseName(Phase p);
