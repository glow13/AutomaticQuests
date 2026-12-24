#pragma once

#include <Geode/modify/GameStatsManager.hpp>

class $modify(GameStatsManagerAQ, GameStatsManager) {

	struct Fields : public GJChallengeDelegate {
		GameStatsManagerAQ* stats = nullptr;

		int m_totalRewards = 0;
		bool m_completed[4] = {false, false, false, false};
		int m_getQuestTries = 0;

		void challengeStatusFinished() override;
		void challengeStatusFailed() override;
	};

	void incrementChallenge(GJChallengeType type, int amount);
	void tryGetChallenges();
	int getQuestRewardsAndReset();
	void resetQuestRewards();

	GJChallengeItem* getCompletedQuest(char const * desc);
	bool parseQuestInfo(char const * desc, int * amount, GJChallengeType * type);

	std::string getQuestDescriptionString(GJChallengeItem* quest);
	std::string getQuestIconString(GJChallengeItem* quest);

	// Automatically casts to the custom manager class
	static inline GameStatsManagerAQ* sharedState() {
		auto stats = GameStatsManager::sharedState();
		return static_cast<GameStatsManagerAQ*>(stats);
	}
};

// Mod utility functions, primarily for mod settings
namespace AutomaticQuests {
	inline bool isModDisabled() {
		return geode::Mod::get()->getSettingValue<bool>("disable-mod");
	}

	inline bool isFeatureDisabled(std::string_view setting) {
		return isModDisabled() || geode::Mod::get()->getSettingValue<bool>(setting);
	}

	inline float getQuestTime() {
		return geode::Mod::get()->getSettingValue<double>("quest-time");
	}
}
