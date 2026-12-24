#include "AutomaticQuestManager.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

void GameStatsManagerAQ::incrementChallenge(GJChallengeType type, int amount) {
	GameStatsManager::incrementChallenge(type, amount);
	if (AutomaticQuests::isFeatureDisabled("auto-claim")) return;

	auto fields = m_fields.self();

	// Check if this completed any quests
	for (int i = 1; i <= 3; i++) {
		auto quest = getChallenge(i);
		if (quest && fields->m_completed[i]) {
			quest->m_count = 0;
			quest->m_canClaim = false;
		} else if (quest && quest->m_challengeType == type && quest->m_canClaim) {
			int reward = quest->m_reward.value();
			fields->m_totalRewards += reward;
			fields->m_completed[i] = true;
			incrementStat("13", reward);

			// Add challenge diamonds
			auto key = getChallengeKey(quest);
			auto object = CCString::createWithFormat("%i", reward);
			m_challengeDiamonds->setObject(object, key);

			log::info("Automatically claimed \"{}\" for {} diamonds", quest->m_name, quest->m_reward);
			processChallengeQueue(i);
		}
	}
}

void GameStatsManagerAQ::resetQuestRewards() {
	auto fields = m_fields.self();
	fields->m_totalRewards = 0;

	fields->m_completed[1] = false;
	fields->m_completed[2] = false;
	fields->m_completed[3] = false;

	tryGetChallenges();
}

// Resets the rewards to zero after use
int GameStatsManagerAQ::getQuestRewardsAndReset() {
	if (int rewards = m_fields->m_totalRewards; rewards > 0) {
		resetQuestRewards();
		return rewards;
	} else return 0;
}

GJChallengeItem* GameStatsManagerAQ::getCompletedQuest(char const * desc) {
	int amount;
	GJChallengeType type;

	if (!parseQuestInfo(desc, &amount, &type)) {
		log::error("Failed to parse quest info!");
		return nullptr;
	}

	for (auto [key, quest] : CCDictionaryExt<std::string, GJChallengeItem*>(m_activeChallenges)) {
		if (static_cast<int>(quest->m_goal) == amount && quest->m_challengeType == type) return quest;
	}

	log::error("Failed to find the completed quest!");
	return nullptr;
}

bool GameStatsManagerAQ::parseQuestInfo(char const * desc, int * amount, GJChallengeType * type) {
	int amountInt;
	std::string typeString;

	std::stringstream ss(desc);
	ss >> typeString >> amountInt >> typeString;

	if (typeString == "Mana") *type = GJChallengeType::Orbs;
	else if (typeString == "Silver") *type = GJChallengeType::UserCoins;
	else if (typeString == "Stars/Moons.") *type = GJChallengeType::Stars;
	else *type = GJChallengeType::Unknown;

	*amount = amountInt;
	return *type != GJChallengeType::Unknown;
}

std::string GameStatsManagerAQ::getQuestDescriptionString(GJChallengeItem* quest) {
	if (quest) {
		auto desc = fmt::format("Collect {} ", static_cast<int>(quest->m_goal));
		switch (quest->m_challengeType) {
			case GJChallengeType::Orbs:
				return desc + "Mana Orbs.";
			case GJChallengeType::UserCoins:
				return desc + "Silver Coins.";
			case GJChallengeType::Stars: [[fallthrough]];
			case GJChallengeType::Moons:
				return desc + "Stars/Moons.";
			case GJChallengeType::Unknown: [[fallthrough]];
			default: break;
		}
	}
	auto currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
	auto timeLeft = (currentTime < m_challengeTime) ? m_challengeTime - currentTime : 0;
	return fmt::format("New quest in {}.", GameToolbox::getTimeString(timeLeft, true));
}

std::string GameStatsManagerAQ::getQuestIconString(GJChallengeItem* quest) {
	if (quest) {
		switch (quest->m_challengeType) {
			case GJChallengeType::Orbs:
				return "currencyOrbIcon_001.png";
			case GJChallengeType::UserCoins:
				return "GJ_coinsIcon2_001.png";
			case GJChallengeType::Stars: [[fallthrough]];
			case GJChallengeType::Moons:
				return "GJ_starsIcon_001.png";
			case GJChallengeType::Unknown: [[fallthrough]];
			default: break;
		}
	}
	return "GJ_timeIcon_001.png";
}

void GameStatsManagerAQ::tryGetChallenges() {
	auto currentTime = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
	if (currentTime > m_challengeTime) resetChallengeTimer(); // m_challengeTime = 0
	if (areChallengesLoaded()) return; // m_challengeTime > 0

	auto fields = m_fields.self();
	fields->m_getQuestTries++;
	fields->stats = this;

	auto manager = GameLevelManager::sharedState();
	manager->m_GJChallengeDelegate = fields;
	manager->getGJChallenges();
}

void GameStatsManagerAQ::Fields::challengeStatusFinished() {
	log::info("Load quests finished!");
	m_getQuestTries = 0;

	// Moved queued quests to the active state if possible
	for (int i = 1; i <= 3; i++) {
		if (!stats->getChallenge(i)) stats->processChallengeQueue(i);
	}
}

void GameStatsManagerAQ::Fields::challengeStatusFailed() {
	if (stats->areChallengesLoaded() || stats->getActionByTag(5)) return;
	log::debug("Load quests failed, retrying request...");

	// Stop trying to get challenges after 30 seconds
	if (m_getQuestTries > 6) {
		log::warn("Load quests failed!");
		m_getQuestTries = 0;
		return;
	}

	auto func = callfunc_selector(GameStatsManagerAQ::tryGetChallenges);
	auto action = CCSequence::createWithTwoActions(CCDelayTime::create(5), CCCallFunc::create(stats, func));
	action->setTag(5);

	auto actions = stats->getActionManager();
	actions->addAction(action, stats, false);
}
