#pragma once
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

enum class CardType : uint8_t
{
  Duke = 0,
  Assassin,
  Captain,
  Ambassador,
  Contessa,
  COUNT
};

struct Card
{
  CardType type = CardType::Duke;
  bool alive = true;
};

struct Player
{
  std::array<Card, 2> cards{};
  int coins = 2;
  bool alive = true;
};

enum class Phase : uint8_t
{
  TurnStart = 0,
  WaitingAction,
  WaitingBlock,
  WaitingChallenge,
  RevealCard,
  Resolving,
  ExchangeSelection,  // Ambassador escolhendo cartas
  GameOver
};

enum class ActionType : uint8_t
{
  Income = 0,
  ForeignAid,
  Coup,
  Tax,          // Duke: +3 coins
  Assassinate,  // Assassin: 3 coins, kill target
  Steal,        // Captain: steal up to 2 coins from target
  Exchange      // Ambassador: swap cards with deck
};

struct PendingAction
{
  ActionType type = ActionType::Income;
  int actor = -1;
  int target = -1;  // -1 se não tem alvo
  bool blocked = false;
  int blocker = -1;  // -1 se não foi bloqueado
  bool challenged = false;
  int challenger = -1;  // -1 se não foi desafiado
  bool challengeToBlock = false;  // true se desafio é ao bloqueio
  CardType blockingCardClaimed = CardType::COUNT;  // qual carta o bloqueador clamou ter
};

struct GameState
{
  std::vector<Player> players;
  int current = 0; // player da vez
  int local = 0;   // player humano
  Phase phase = Phase::TurnStart;

  uint32_t seed = 0x12345678u; // RNG simples determinístico

  // Baralho da Corte
  std::vector<CardType> deck;

  // Estado da máquina de estados
  PendingAction pending{};
  int waitingForPlayer = -1;  // qual jogador deve decidir agora
  int revealedPlayer = -1;     // jogador revelando carta (para RevealCard)
  int revealedCardIndex = -1;  // índice da carta revelada
  
  // Reveal Timer (para feedback visual)
  float revealTimer = 0.0f;
  const float revealDuration = 5.0f;
  CardType lastRevealedCard = CardType::COUNT;

  // Histórico de ações
  std::vector<std::string> history;
};

// --------------------------
// API (pura: sem Vulkan, sem Window)
// --------------------------
void initNewGame(GameState &s, int numPlayers, uint32_t seed, int localPlayer = 0);

// Deck Management
void initDeck(GameState &s);
void shuffleDeck(GameState &s);
CardType drawCard(GameState &s);
void returnCard(GameState &s, CardType card);

bool isPlayerAlive(const GameState &s, int idx);
int aliveCount(const GameState &s);
int nextAlivePlayer(const GameState &s, int fromIdx);

// Avança para o próximo jogador vivo e ajusta phase.
void advanceTurn(GameState &s);

// “Perder influência”: mata uma carta (0/1), atualiza alive e pode encerrar jogo.
bool loseInfluence(GameState &s, int playerIdx, int cardIndex);

// Ações básicas (sem desafio/blefe por enquanto)
bool applyAction(GameState &s, ActionType a, int actorIdx);

// Coup com alvo explícito (UI)
bool applyCoup(GameState &s, int actorIdx, int targetIdx);

// Bot simples (para pular turnos rápido)
void botPlayTurn(GameState &s);
void botHandleRevealCard(GameState &s);

// Máquina de Estados - Transições
bool startAction(GameState &s, ActionType a, int actorIdx, int targetIdx = -1);
bool blockAction(GameState &s, int blockerIdx, CardType blockingCard);
bool challengeAction(GameState &s, int challengerIdx);
bool challengeBlock(GameState &s, int challengerIdx);
bool resolveAction(GameState &s);
void nextPhase(GameState &s);

// Helper para bloqueios
std::vector<CardType> getBlockingCards(ActionType a);

// Máquina de Estados - Validação
bool canBlock(const GameState &s, int playerIdx);
bool canChallenge(const GameState &s, int playerIdx);
std::vector<int> getValidBlockers(const GameState &s);
std::vector<int> getValidChallengers(const GameState &s);

// Máquina de Estados - Resolução
bool resolveChallenge(GameState &s, bool challengerWon);
bool applyActionEffect(GameState &s);

// Histórico
void pushHistory(GameState &s, const std::string &msg);

// Utils
std::string_view cardTypeName(CardType t);
std::string_view actionName(ActionType a);
std::string_view phaseName(Phase p);
