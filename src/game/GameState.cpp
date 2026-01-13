#include "game/GameState.hpp"
#include "core/Log.hpp"

#include <algorithm>
#include <cstdint>

static uint32_t xorshift32(uint32_t &state) {
  uint32_t x = state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  state = x;
  return x;
}

static int rngRange(uint32_t &seed, int lo, int hi) {
  if (hi < lo)
    std::swap(lo, hi);
  const uint32_t r = xorshift32(seed);
  const uint32_t span = (uint32_t)(hi - lo + 1);
  return lo + (int)(r % span);
}

std::string_view cardTypeName(CardType t) {
  switch (t) {
  case CardType::Duke:
    return "Duke";
  case CardType::Assassin:
    return "Assassin";
  case CardType::Captain:
    return "Captain";
  case CardType::Ambassador:
    return "Ambassador";
  case CardType::Contessa:
    return "Contessa";
  default:
    return "Unknown";
  }
}

std::string_view actionName(ActionType a) {
  switch (a) {
  case ActionType::Income:
    return "Income";
  case ActionType::ForeignAid:
    return "ForeignAid";
  case ActionType::Coup:
    return "Coup";
  case ActionType::Tax:
    return "Tax";
  case ActionType::Assassinate:
    return "Assassinate";
  case ActionType::Steal:
    return "Steal";
  case ActionType::Exchange:
    return "Exchange";
  default:
    return "Unknown";
  }
}

std::string_view phaseName(Phase p) {
  switch (p) {
  case Phase::TurnStart:
    return "TurnStart";
  case Phase::WaitingAction:
    return "WaitingAction";
  case Phase::WaitingBlock:
    return "WaitingBlock";
  case Phase::WaitingChallenge:
    return "WaitingChallenge";
  case Phase::RevealCard:
    return "RevealCard";
  case Phase::Resolving:
    return "Resolving";
  case Phase::ExchangeSelection:
    return "ExchangeSelection";
  case Phase::GameOver:
    return "GameOver";
  default:
    return "Unknown";
  }
}

void pushHistory(GameState &s, const std::string &msg) {
  const size_t maxHistory = 256;
  s.history.push_back(msg);

  if (s.history.size() > maxHistory) {
    s.history.erase(s.history.begin());
  }
}

bool isPlayerAlive(const GameState &s, int idx) {
  if (idx < 0 || idx >= (int)s.players.size())
    return false;
  return s.players[(size_t)idx].alive;
}

int aliveCount(const GameState &s) {
  int c = 0;
  for (const auto &p : s.players)
    if (p.alive)
      c++;
  return c;
}

int nextAlivePlayer(const GameState &s, int fromIdx) {
  const int n = (int)s.players.size();
  if (n <= 0)
    return -1;
  int i = fromIdx;
  for (int step = 0; step < n; ++step) {
    i = (i + 1) % n;
    if (s.players[(size_t)i].alive)
      return i;
  }
  return fromIdx;
}

void initDeck(GameState &s) {
  s.deck.clear();

  for (int t = 0; t < (int)CardType::COUNT; ++t) {
    for (int c = 0; c < 3; ++c) {
      s.deck.push_back((CardType)t);
    }
  }
  shuffleDeck(s);
  LOGI("Deck initialized with %zu cards", s.deck.size());
}

void shuffleDeck(GameState &s) {

  const int n = (int)s.deck.size();
  for (int i = n - 1; i > 0; --i) {
    const int j = rngRange(s.seed, 0, i);
    std::swap(s.deck[(size_t)i], s.deck[(size_t)j]);
  }
}

CardType drawCard(GameState &s) {
  if (s.deck.empty()) {
    LOGE("ERROR: Trying to draw from empty deck!");
    return CardType::Duke;
  }
  const CardType card = s.deck.back();
  s.deck.pop_back();
  return card;
}

void returnCard(GameState &s, CardType card) { s.deck.push_back(card); }

void initNewGame(GameState &s, int numPlayers, uint32_t seed, int localPlayer) {
  if (numPlayers < 2)
    numPlayers = 2;
  if (numPlayers > 8)
    numPlayers = 8;

  s.players.clear();
  s.players.resize((size_t)numPlayers);

  s.seed = seed;
  s.local = std::clamp(localPlayer, 0, numPlayers - 1);
  s.current = 0;
  s.phase = Phase::TurnStart;

  s.pending = PendingAction{};
  s.waitingForPlayer = -1;
  s.revealedPlayer = -1;
  s.revealedCardIndex = -1;

  s.history.clear();

  initDeck(s);

  for (int i = 0; i < numPlayers; ++i) {
    Player &p = s.players[(size_t)i];
    p.alive = true;
    p.coins = 2;

    for (int c = 0; c < 2; ++c) {
      p.cards[c].type = drawCard(s);
      p.cards[c].alive = true;
    }
  }

  pushHistory(s,
              "Game started with " + std::to_string(numPlayers) + " players");
  LOGI("InitNewGame: %d players, %zu cards remaining in deck", numPlayers,
       s.deck.size());
}

static void refreshAlive(Player &p) {
  const bool a0 = p.cards[0].alive;
  const bool a1 = p.cards[1].alive;
  p.alive = (a0 || a1);
}

bool loseInfluence(GameState &s, int playerIdx, int cardIndex) {
  if (s.phase == Phase::GameOver)
    return false;
  if (playerIdx < 0 || playerIdx >= (int)s.players.size())
    return false;
  if (cardIndex < 0 || cardIndex > 1)
    return false;

  Player &p = s.players[(size_t)playerIdx];
  if (!p.alive)
    return false;
  if (!p.cards[(size_t)cardIndex].alive)
    return false;

  p.cards[(size_t)cardIndex].alive = false;
  refreshAlive(p);

  const CardType cardType = p.cards[(size_t)cardIndex].type;
  pushHistory(s, "P" + std::to_string(playerIdx) + " lost " +
                     std::string(cardTypeName(cardType)));

  if (aliveCount(s) <= 1) {
    s.phase = Phase::GameOver;
    pushHistory(s, "Game Over!");
  }
  return true;
}

void advanceTurn(GameState &s) {
  if (s.phase == Phase::GameOver)
    return;
  const int nxt = nextAlivePlayer(s, s.current);
  s.current = nxt;

  s.pending = PendingAction{};
  s.waitingForPlayer = -1;
  s.revealedPlayer = -1;
  s.revealedCardIndex = -1;

  if (aliveCount(s) <= 1) {
    s.phase = Phase::GameOver;
  } else {
    s.phase = Phase::TurnStart;
  }
}

static int pickAliveCardIndex(GameState &s, int playerIdx) {
  Player &p = s.players[(size_t)playerIdx];
  const bool a0 = p.cards[0].alive;
  const bool a1 = p.cards[1].alive;
  if (a0 && a1)
    return rngRange(s.seed, 0, 1);
  if (a0)
    return 0;
  if (a1)
    return 1;
  return -1;
}

static int pickCoupTargetAuto(const GameState &s, int actorIdx) {

  int t = nextAlivePlayer(s, actorIdx);
  if (t == actorIdx)
    return -1;
  return t;
}

bool applyCoup(GameState &s, int actorIdx, int targetIdx) {
  if (s.phase == Phase::GameOver)
    return false;
  if (actorIdx < 0 || actorIdx >= (int)s.players.size())
    return false;
  if (targetIdx < 0 || targetIdx >= (int)s.players.size())
    return false;
  if (actorIdx == targetIdx)
    return false;

  Player &actor = s.players[(size_t)actorIdx];
  Player &target = s.players[(size_t)targetIdx];
  if (!actor.alive)
    return false;
  if (!target.alive)
    return false;

  if (actor.coins < 7)
    return false;

  actor.coins -= 7;

  const int ci = pickAliveCardIndex(s, targetIdx);
  if (ci >= 0) {
    (void)loseInfluence(s, targetIdx, ci);
    LOGI("ACTION Coup (P%d -> P%d) matou carta %d | actorCoins=%d", actorIdx,
         targetIdx, ci, actor.coins);
  }
  return true;
}

bool applyAction(GameState &s, ActionType a, int actorIdx) {
  if (s.phase == Phase::GameOver)
    return false;
  if (actorIdx < 0 || actorIdx >= (int)s.players.size())
    return false;

  Player &actor = s.players[(size_t)actorIdx];
  if (!actor.alive)
    return false;

  switch (a) {
  case ActionType::Income: {
    actor.coins += 1;
    LOGI("ACTION Income (P%d) -> coins=%d", actorIdx, actor.coins);
    return true;
  }
  case ActionType::ForeignAid: {
    actor.coins += 2;
    LOGI("ACTION ForeignAid (P%d) -> coins=%d", actorIdx, actor.coins);
    return true;
  }
  case ActionType::Coup: {
    const int target = pickCoupTargetAuto(s, actorIdx);
    if (target < 0)
      return false;
    return applyCoup(s, actorIdx, target);
  }
  default:
    return false;
  }
}

void botPlayTurn(GameState &s) {
  if (s.phase == Phase::GameOver)
    return;
  const int a = s.current;
  if (a < 0 || a >= (int)s.players.size())
    return;
  if (!s.players[(size_t)a].alive)
    return;

  if (s.phase == Phase::TurnStart && a == s.current) {

    if (s.players[(size_t)a].coins >= 7) {
      const int target = pickCoupTargetAuto(s, a);
      if (target >= 0) {
        (void)startAction(s, ActionType::Coup, a, target);
      }
      return;
    }

    const int r = rngRange(s.seed, 0, 1);
    if (r == 0)
      (void)startAction(s, ActionType::ForeignAid, a);
    else
      (void)startAction(s, ActionType::Income, a);
  } else if (s.phase == Phase::WaitingBlock && s.waitingForPlayer == a) {

    nextPhase(s);
  } else if (s.phase == Phase::WaitingChallenge && s.waitingForPlayer == a) {

    nextPhase(s);
  }
}

void botHandleRevealCard(GameState &s) {
  if (s.phase != Phase::RevealCard)
    return;
  if (s.revealedPlayer < 0 || s.revealedPlayer == s.local)
    return;
  if (s.revealedCardIndex >= 0)
    return;

  const Player &bot = s.players[(size_t)s.revealedPlayer];

  CardType requiredCard = CardType::COUNT;
  if (s.pending.challengeToBlock)
    requiredCard = s.pending.blockingCardClaimed;
  else {
    switch (s.pending.type) {
    case ActionType::Tax:
      requiredCard = CardType::Duke;
      break;
    case ActionType::Assassinate:
      requiredCard = CardType::Assassin;
      break;
    case ActionType::Steal:
      requiredCard = CardType::Captain;
      break;
    case ActionType::Exchange:
      requiredCard = CardType::Ambassador;
      break;
    default:
      break;
    }
  }

  int cardToReveal = -1;
  for (int i = 0; i < 2; ++i) {
    if (bot.cards[i].alive && bot.cards[i].type == requiredCard) {
      cardToReveal = i;
      break;
    }
  }

  if (cardToReveal < 0) {

    std::vector<int> aliveCards;
    for (int i = 0; i < 2; ++i)
      if (bot.cards[i].alive)
        aliveCards.push_back(i);

    if (!aliveCards.empty())
      cardToReveal =
          aliveCards[(size_t)rngRange(s.seed, 0, (int)aliveCards.size() - 1)];
  }

  if (cardToReveal >= 0) {
    s.revealedCardIndex = cardToReveal;
    const bool hasCard = (bot.cards[(size_t)cardToReveal].type == requiredCard);
    LOGI("BOT P%d revealing card %d (%s), required: %s, hasCard: %s",
         s.revealedPlayer, cardToReveal,
         cardTypeName(bot.cards[(size_t)cardToReveal].type).data(),
         cardTypeName(requiredCard).data(), hasCard ? "YES" : "NO");
    (void)resolveChallenge(s, !hasCard);
  }
}

static bool actionCanBeBlocked(ActionType a) {
  return (a == ActionType::ForeignAid || a == ActionType::Assassinate ||
          a == ActionType::Steal);
}

static bool actionCanBeChallenged(ActionType a) {

  return (a != ActionType::Income && a != ActionType::Coup &&
          a != ActionType::ForeignAid);
}

std::vector<CardType> getBlockingCards(ActionType a) {
  std::vector<CardType> cards;
  if (a == ActionType::ForeignAid)
    cards.push_back(CardType::Duke);
  else if (a == ActionType::Assassinate)
    cards.push_back(CardType::Contessa);
  else if (a == ActionType::Steal) {
    cards.push_back(CardType::Captain);
    cards.push_back(CardType::Ambassador);
  }
  return cards;
}

bool canBlock(const GameState &s, int playerIdx) {
  if (s.phase != Phase::WaitingBlock)
    return false;
  if (playerIdx < 0 || playerIdx >= (int)s.players.size())
    return false;
  if (!isPlayerAlive(s, playerIdx))
    return false;
  if (playerIdx == s.pending.actor)
    return false;
  if (s.pending.blocked)
    return false;

  if (!actionCanBeBlocked(s.pending.type))
    return false;

  return true;
}

bool canChallenge(const GameState &s, int playerIdx) {
  if (s.phase != Phase::WaitingChallenge)
    return false;
  if (playerIdx < 0 || playerIdx >= (int)s.players.size())
    return false;
  if (!isPlayerAlive(s, playerIdx))
    return false;
  if (s.pending.challenged)
    return false;

  if (s.pending.blocked) {
    if (playerIdx == s.pending.blocker)
      return false;
  } else {
    if (playerIdx == s.pending.actor)
      return false;
  }

  return true;
}

std::vector<int> getValidBlockers(const GameState &s) {
  std::vector<int> blockers;
  if (s.phase != Phase::WaitingBlock)
    return blockers;

  for (int i = 0; i < (int)s.players.size(); ++i) {
    if (canBlock(s, i))
      blockers.push_back(i);
  }
  return blockers;
}

std::vector<int> getValidChallengers(const GameState &s) {
  std::vector<int> challengers;
  if (s.phase != Phase::WaitingChallenge)
    return challengers;

  for (int i = 0; i < (int)s.players.size(); ++i) {
    if (canChallenge(s, i))
      challengers.push_back(i);
  }
  return challengers;
}

bool startAction(GameState &s, ActionType a, int actorIdx, int targetIdx) {
  if (s.phase != Phase::TurnStart)
    return false;
  if (actorIdx < 0 || actorIdx >= (int)s.players.size())
    return false;
  if (!isPlayerAlive(s, actorIdx))
    return false;
  if (actorIdx != s.current)
    return false;

  const Player &actor = s.players[(size_t)actorIdx];

  if (actor.coins >= 10 && a != ActionType::Coup) {
    LOGE("ERROR: P%d must Coup with %d coins", actorIdx, actor.coins);
    return false;
  }

  if (a == ActionType::Coup) {
    if (actor.coins < 7)
      return false;
    if (targetIdx < 0 || targetIdx >= (int)s.players.size())
      return false;
    if (targetIdx == actorIdx)
      return false;
    if (!isPlayerAlive(s, targetIdx))
      return false;
  } else if (a == ActionType::Assassinate) {
    if (actor.coins < 3)
      return false;
    if (targetIdx < 0 || targetIdx >= (int)s.players.size())
      return false;
    if (targetIdx == actorIdx)
      return false;
    if (!isPlayerAlive(s, targetIdx))
      return false;
  } else if (a == ActionType::Steal) {
    if (targetIdx < 0 || targetIdx >= (int)s.players.size())
      return false;
    if (targetIdx == actorIdx)
      return false;
    if (!isPlayerAlive(s, targetIdx))
      return false;
    if (s.players[(size_t)targetIdx].coins <= 0)
      return false;
  } else if (a == ActionType::Exchange) {
    if (s.deck.size() < 2) {
      LOGE("ERROR: Not enough cards in deck for Exchange");
      return false;
    }
  }

  s.pending = PendingAction{};
  s.pending.type = a;
  s.pending.actor = actorIdx;
  s.pending.target = targetIdx;

  if (actionCanBeChallenged(a)) {

    s.phase = Phase::WaitingChallenge;
    s.pending.challengeToBlock = false;
    s.waitingForPlayer = -1;
  } else if (actionCanBeBlocked(a)) {

    s.phase = Phase::WaitingBlock;
    if (a == ActionType::ForeignAid) {
      s.waitingForPlayer = -1;
    } else {
      s.waitingForPlayer = targetIdx;
    }
  } else {

    s.phase = Phase::Resolving;
    s.waitingForPlayer = -1;
  }

  std::string msg =
      "P" + std::to_string(actorIdx) + ": " + std::string(actionName(a));
  if (targetIdx >= 0)
    msg += " -> P" + std::to_string(targetIdx);
  pushHistory(s, msg);

  LOGI("ACTION started: %s by P%d (target=%d) -> phase=%s",
       actionName(a).data(), actorIdx, targetIdx, phaseName(s.phase).data());
  return true;
}

bool blockAction(GameState &s, int blockerIdx, CardType blockingCard) {
  if (s.phase != Phase::WaitingBlock)
    return false;
  if (!canBlock(s, blockerIdx))
    return false;

  const std::vector<CardType> validCards = getBlockingCards(s.pending.type);
  bool valid = false;
  for (CardType c : validCards) {
    if (c == blockingCard) {
      valid = true;
      break;
    }
  }
  if (!valid) {
    LOGE("ERROR: Invalid blocking card %s for action %s",
         cardTypeName(blockingCard).data(), actionName(s.pending.type).data());
    return false;
  }

  s.pending.blocked = true;
  s.pending.blocker = blockerIdx;
  s.pending.blockingCardClaimed = blockingCard;

  s.phase = Phase::WaitingChallenge;
  s.pending.challengeToBlock = true;
  s.waitingForPlayer = -1;

  pushHistory(s, "P" + std::to_string(blockerIdx) + " blocked with " +
                     std::string(cardTypeName(blockingCard)));

  LOGI("ACTION blocked: P%d blocked %s by P%d with %s", blockerIdx,
       actionName(s.pending.type).data(), s.pending.actor,
       cardTypeName(blockingCard).data());
  return true;
}

bool challengeAction(GameState &s, int challengerIdx) {
  if (s.phase != Phase::WaitingChallenge)
    return false;
  if (s.pending.challengeToBlock)
    return false;
  if (!canChallenge(s, challengerIdx))
    return false;

  s.pending.challenged = true;
  s.pending.challenger = challengerIdx;
  s.pending.challengeToBlock = false;
  s.phase = Phase::RevealCard;
  s.revealedPlayer = s.pending.actor;
  s.revealedCardIndex = -1;

  pushHistory(s, "P" + std::to_string(challengerIdx) + " challenged P" +
                     std::to_string(s.pending.actor));

  LOGI("ACTION challenged: P%d challenged %s by P%d", challengerIdx,
       actionName(s.pending.type).data(), s.pending.actor);
  return true;
}

bool challengeBlock(GameState &s, int challengerIdx) {
  if (s.phase != Phase::WaitingChallenge)
    return false;
  if (!s.pending.blocked)
    return false;
  if (!canChallenge(s, challengerIdx))
    return false;

  s.pending.challenged = true;
  s.pending.challenger = challengerIdx;
  s.pending.challengeToBlock = true;
  s.phase = Phase::RevealCard;
  s.revealedPlayer = s.pending.blocker;
  s.revealedCardIndex = -1;

  pushHistory(s, "P" + std::to_string(challengerIdx) +
                     " challenged block by P" +
                     std::to_string(s.pending.blocker));

  LOGI("BLOCK challenged: P%d challenged block by P%d", challengerIdx,
       s.pending.blocker);
  return true;
}

void nextPhase(GameState &s) {

  if (s.phase == Phase::WaitingChallenge) {

    if (s.pending.challengeToBlock) {

      s.phase = Phase::Resolving;
      s.waitingForPlayer = -1;
    } else {

      if (actionCanBeBlocked(s.pending.type)) {
        s.phase = Phase::WaitingBlock;
        if (s.pending.type == ActionType::ForeignAid) {
          s.waitingForPlayer = -1;
        } else {
          s.waitingForPlayer = s.pending.target;
        }
      } else {
        s.phase = Phase::Resolving;
        s.waitingForPlayer = -1;
      }
    }
  } else if (s.phase == Phase::WaitingBlock) {

    s.phase = Phase::Resolving;
    s.waitingForPlayer = -1;
  } else if (s.phase == Phase::Resolving) {

    s.phase = Phase::TurnStart;
    advanceTurn(s);
  }
}

bool resolveChallenge(GameState &s, bool challengerWon) {
  if (s.phase != Phase::RevealCard)
    return false;
  if (s.revealedCardIndex < 0 || s.revealedCardIndex > 1)
    return false;

  const int revealed = s.revealedPlayer;
  const int challenger = s.pending.challenger;

  CardType requiredCard = CardType::COUNT;
  if (s.pending.challengeToBlock) {

    requiredCard = s.pending.blockingCardClaimed;
  } else {

    switch (s.pending.type) {
    case ActionType::Tax:
      requiredCard = CardType::Duke;
      break;
    case ActionType::Assassinate:
      requiredCard = CardType::Assassin;
      break;
    case ActionType::Steal:
      requiredCard = CardType::Captain;
      break;
    case ActionType::Exchange:
      requiredCard = CardType::Ambassador;
      break;
    case ActionType::ForeignAid:
      requiredCard = CardType::Duke;
      break;
    default:
      break;
    }
  }

  const Card &card =
      s.players[(size_t)revealed].cards[(size_t)s.revealedCardIndex];
  const bool hasCard =
      (requiredCard != CardType::COUNT && card.type == requiredCard);

  if (s.pending.challengeToBlock) {

    if (challengerWon && !hasCard) {

      (void)loseInfluence(s, revealed, s.revealedCardIndex);
      s.pending.blocked = false;
      s.pending.blocker = -1;
      LOGI("CHALLENGE WON: P%d lost influence (no blocking card)", revealed);
    } else if (!challengerWon && hasCard) {

      const int challengerCard = pickAliveCardIndex(s, challenger);
      if (challengerCard >= 0)
        (void)loseInfluence(s, challenger, challengerCard);

      returnCard(s, card.type);
      shuffleDeck(s);
      CardType newCard = drawCard(s);
      s.players[(size_t)revealed].cards[(size_t)s.revealedCardIndex].type =
          newCard;

      LOGI("CHALLENGE LOST: P%d lost influence, P%d swapped card %s for %s",
           challenger, revealed, cardTypeName(card.type).data(),
           cardTypeName(newCard).data());
    }
  } else {

    if (challengerWon && !hasCard) {

      (void)loseInfluence(s, revealed, s.revealedCardIndex);
      s.pending.type = ActionType::Income;
      LOGI("CHALLENGE WON: P%d lost influence (no action card)", revealed);
    } else if (!challengerWon && hasCard) {

      const int challengerCard = pickAliveCardIndex(s, challenger);
      if (challengerCard >= 0)
        (void)loseInfluence(s, challenger, challengerCard);

      returnCard(s, card.type);
      shuffleDeck(s);
      CardType newCard = drawCard(s);
      s.players[(size_t)revealed].cards[(size_t)s.revealedCardIndex].type =
          newCard;

      LOGI("CHALLENGE LOST: P%d lost influence, P%d swapped card %s for %s",
           challenger, revealed, cardTypeName(card.type).data(),
           cardTypeName(newCard).data());
    }
  }

  s.lastRevealedCard = card.type;
  s.revealTimer = s.revealDuration;

  s.phase = Phase::Resolving;
  s.revealedPlayer = -1;
  s.revealedCardIndex = -1;
  return true;
}

bool applyActionEffect(GameState &s) {
  if (s.phase != Phase::Resolving)
    return false;

  bool shouldApply = false;

  if (s.pending.blocked && !s.pending.challenged) {

    LOGI("ACTION blocked - no effect");
    shouldApply = false;
  } else if (s.pending.blocked && s.pending.challenged &&
             s.pending.challengeToBlock) {

    shouldApply = !s.pending.blocked;
    if (shouldApply)
      LOGI("BLOCK failed challenge - action proceeds");
    else
      LOGI("BLOCK won challenge - action blocked");
  } else if (s.pending.challenged && !s.pending.challengeToBlock) {

    shouldApply = (s.pending.type != ActionType::Income);
    if (shouldApply)
      LOGI("ACTION won challenge - action proceeds");
    else
      LOGI("ACTION cancelled by challenge");
  } else {

    shouldApply = true;
  }

  if (shouldApply) {
    const int actor = s.pending.actor;
    const int target = s.pending.target;

    switch (s.pending.type) {
    case ActionType::Income:
      s.players[(size_t)actor].coins += 1;
      pushHistory(s, "P" + std::to_string(actor) + " took Income (+1 coin)");
      LOGI("ACTION Income (P%d) -> coins=%d", actor,
           s.players[(size_t)actor].coins);
      break;

    case ActionType::ForeignAid:
      s.players[(size_t)actor].coins += 2;
      pushHistory(s,
                  "P" + std::to_string(actor) + " took Foreign Aid (+2 coins)");
      LOGI("ACTION ForeignAid (P%d) -> coins=%d", actor,
           s.players[(size_t)actor].coins);
      break;

    case ActionType::Coup:
      if (target >= 0 && target < (int)s.players.size()) {
        s.players[(size_t)actor].coins -= 7;
        const int ci = pickAliveCardIndex(s, target);
        if (ci >= 0) {
          (void)loseInfluence(s, target, ci);
          pushHistory(s, "P" + std::to_string(actor) + " Coup'd P" +
                             std::to_string(target));
          LOGI("ACTION Coup (P%d -> P%d) matou carta %d", actor, target, ci);
        }
      }
      break;

    case ActionType::Tax:
      s.players[(size_t)actor].coins += 3;
      pushHistory(s,
                  "P" + std::to_string(actor) + " used Tax (Duke, +3 coins)");
      LOGI("ACTION Tax (P%d) -> coins=%d", actor,
           s.players[(size_t)actor].coins);
      break;

    case ActionType::Assassinate:
      if (target >= 0 && target < (int)s.players.size()) {
        s.players[(size_t)actor].coins -= 3;
        const int ci = pickAliveCardIndex(s, target);
        if (ci >= 0) {
          (void)loseInfluence(s, target, ci);
          pushHistory(s, "P" + std::to_string(actor) + " assassinated P" +
                             std::to_string(target) + " (Assassin)");
          LOGI("ACTION Assassinate (P%d -> P%d) killed card %d", actor, target,
               ci);
        }
      }
      break;

    case ActionType::Steal:
      if (target >= 0 && target < (int)s.players.size()) {
        Player &targetPlayer = s.players[(size_t)target];
        const int stolen = std::min(2, targetPlayer.coins);
        targetPlayer.coins -= stolen;
        s.players[(size_t)actor].coins += stolen;
        pushHistory(s, "P" + std::to_string(actor) + " stole " +
                           std::to_string(stolen) + " coins from P" +
                           std::to_string(target) + " (Captain)");
        LOGI("ACTION Steal (P%d -> P%d) stole %d coins", actor, target, stolen);
      }
      break;

    case ActionType::Exchange:

      s.phase = Phase::ExchangeSelection;
      s.waitingForPlayer = actor;
      pushHistory(s,
                  "P" + std::to_string(actor) + " used Exchange (Ambassador)");
      LOGI("ACTION Exchange (P%d) - entering ExchangeSelection", actor);
      return true;
    }
  }

  s.pending = PendingAction{};
  s.waitingForPlayer = -1;
  nextPhase(s);
  return true;
}

bool resolveAction(GameState &s) { return applyActionEffect(s); }
