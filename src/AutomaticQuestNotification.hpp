#pragma once

#include <Geode/modify/AchievementBar.hpp>

class $modify(AchievementBarAQ, AchievementBar) {

	struct Fields {
        geode::Label* m_newTitleLabel;
		TextArea* m_newAchievementDescription;
		cocos2d::CCSprite* m_newAchievementSprite;
    };

	bool init(char const * title, char const * desc, char const * icon, bool isQuest);
	void setOpacity(unsigned char alpha);
	void show();
};
