#include "emilitarymoreinfowidget.h"

#include "engine/egameboard.h"
#include "buildings/etriremewharf.h"
#include "characters/esoldierbanner.h"
#include "characters/etrireme.h"
#include "elabel.h"
#include "emicrobutton.h"
#include "elanguage.h"
#include "escrollwidget.h"

#include <algorithm>

eMilitaryMoreInfoWidget::eMilitaryMoreInfoWidget(
        eMainWindow* const window,
        eMainWidget* const mw) :
    eInfoWidget(window, mw, false, false) {}

void sArmySectionButtonUpdate(const stdsptr<eSoldierBanner>& b,
                              eMicroButton* const mb) {
    if(b->isAbroad()) { // abroad
        mb->setText(eLanguage::zeusText(51, 24));
        mb->setTooltip(eLanguage::zeusText(51, 31));
    } else if(b->fighting()) { // fighting
        mb->setText(eLanguage::zeusText(51, 23));
        mb->setTooltip(eLanguage::zeusText(51, 27));
        mb->setPressAction([b, mb]() {
            b->goHome();
            sArmySectionButtonUpdate(b, mb);
        });
    } else if(b->isGoingHome()) { // going home
        mb->setText(eLanguage::zeusText(51, 21));
        mb->setTooltip(eLanguage::zeusText(51, 28));
        mb->setPressAction([b, mb]() {
            b->backFromHome();
            sArmySectionButtonUpdate(b, mb);
        });
    } else if(b->isHome()) { // at home
        mb->setText(eLanguage::zeusText(51, 18));
        mb->setTooltip(eLanguage::zeusText(51, 25));
        mb->setPressAction([b, mb]() {
            b->backFromHome();
            sArmySectionButtonUpdate(b, mb);
        });
    } else if(b->stationary()) { // still
        mb->setText(eLanguage::zeusText(51, 19));
        mb->setTooltip(eLanguage::zeusText(51, 26));
        mb->setPressAction([b, mb]() {
            b->goHome();
            sArmySectionButtonUpdate(b, mb);
        });
    } else { // marching
        mb->setText(eLanguage::zeusText(51, 20));
        mb->setTooltip(eLanguage::zeusText(51, 27));
        mb->setPressAction([b, mb]() {
            b->goHome();
            sArmySectionButtonUpdate(b, mb);
        });
    }
}

class eArmySection : public eFramedWidget {
public:
    using eFramedWidget::eFramedWidget;

    using eBanners = std::vector<stdsptr<eSoldierBanner>>;
    void initialize(const std::string& name,
                    const eBanners& banners,
                    const bool atlantean) {
        setType(eFrameType::inner);

        int abroad = 0;
        for(const auto& b : banners) {
            if(b->isAbroad()) abroad++;
        }
        const int nb = banners.size();
        const int notAbroad = nb - abroad;
        const int maxBanners = std::max(6, notAbroad);
        const bool scroll = nb > maxBanners;

        const auto res = resolution();
        const auto uiScale = res.uiScale();
        const auto& intrfc = eGameTextures::interface();
        const auto& coll = intrfc[static_cast<int>(uiScale)];
        const int p = padding();

        const auto inner = new eWidget(window());
        inner->setNoPadding();
        const int iw = width() - 2*p;
        inner->setWidth(iw);

        eScrollWidget* scrollW = nullptr;
        eWidget* scrollableW = nullptr;
        if(scroll) {
            scrollW = new eScrollWidget(window());
            scrollW->setWidth(iw);
            scrollW->setNoPadding();
            inner->addWidget(scrollW);

            scrollableW = new eWidget(window());
            scrollableW->setWidth(iw);
            scrollableW->setNoPadding();
            scrollW->setScrollArea(scrollableW);
        }

        if(!name.empty()) {
            const auto rowW = new eWidget(window());
            rowW->setNoPadding();
            rowW->setWidth(inner->width() - 2*p);

            const auto nameL = new eLabel(window());
            nameL->setNoPadding();
            nameL->setTinyFontSize();
            nameL->setText(name);
            nameL->fitContent();
            rowW->addWidget(nameL);

            const auto troopsL = new eLabel(window());
            troopsL->setNoPadding();
            troopsL->setTinyFontSize();
            troopsL->setText(eLanguage::zeusText(51, 17));
            troopsL->fitContent();
            rowW->addWidget(troopsL);
            troopsL->align(eAlignment::right);

            rowW->fitHeight();
            addWidget(rowW);
            rowW->setX(p);
        }

        if(banners.empty()) {
            const auto noneL = new eLabel(window());
            noneL->setNoPadding();
            noneL->setTinyFontSize();
            noneL->setText(eLanguage::zeusText(283, 12));
            noneL->fitContent();
            inner->addWidget(noneL);
        }

        bool first = true;
        for(const auto& b : banners) {
            const auto w = new eWidget(window());
            w->setNoPadding();
            w->setWidth(inner->width());

            const int id = b->id();
            const auto type = b->type();
            if(type == eBannerType::rockThrower ||
               type == eBannerType::hoplite ||
               type == eBannerType::horseman) {
                const auto& bnrs = coll.fInterfaceBanners;
                const auto& bnr = bnrs.getTexture(id % bnrs.size());
                const auto bnrl = new eLabel(window());
                bnrl->setTexture(bnr);
                bnrl->setNoPadding();
                bnrl->fitContent();
                w->addWidget(bnrl);
            }

            {
                stdsptr<eTexture> tex;
                bool valid = false;
                if(atlantean && type != eBannerType::amazon &&
                   type != eBannerType::aresWarrior) {
                    const auto& tops = coll.fPoseidonInterfaceBannerTops;
                    int topId = 0;
                    switch(type) {
                    case eBannerType::horseman:
                        topId = 0;
                        valid = true;
                        break;
                    case eBannerType::hoplite:
                        topId = 2;
                        valid = true;
                        break;
                    case eBannerType::rockThrower:
                        topId = 1;
                        valid = true;
                        break;
                    default:
                        topId = 0;
                        valid = false;
                        break;
                    }

                    tex = tops.getTexture(topId);
                } else {
                    const auto& tops = coll.fInterfaceBannerTops;
                    int topId = 0;
                    switch(type) {
                    case eBannerType::horseman:
                        topId = 0;
                        valid = true;
                        break;
                    case eBannerType::hoplite:
                        topId = 1;
                        valid = true;
                        break;
                    case eBannerType::rockThrower:
                        topId = 2;
                        valid = true;
                        break;
                    case eBannerType::amazon:
                        topId = 4;
                        valid = true;
                        break;
                    case eBannerType::aresWarrior:
                        topId = 5;
                        valid = true;
                        break;
                    default:
                        topId = 0;
                        valid = false;
                        break;
                    }

                    tex = tops.getTexture(topId);
                }
                const auto bnrl = new eLabel(window());
                bnrl->setTexture(tex);
                bnrl->setNoPadding();
                bnrl->fitContent();
                w->addWidget(bnrl);
                bnrl->setVisible(valid);
            }

            {
                const auto titlel = new eLabel(window());
                titlel->setTinyFontSize();
                titlel->setNoPadding();
                titlel->setText(b->name());
                titlel->fitContent();
                w->addWidget(titlel);
            }
            w->stackHorizontally();

            const auto ww = new eWidget(window());
            ww->setNoPadding();

            const auto cLabel = new eLabel(window());
            cLabel->setNoPadding();
            cLabel->setTinyFontSize();
            cLabel->setText(std::to_string(b->count()));
            cLabel->fitContent();
            ww->addWidget(cLabel);

            const double mult = res.multiplier();

            const int microW = std::round(70*mult);

            const auto mb = new eMicroButton(window());
            mb->setNoPadding();
            mb->setTinyFontSize();
            sArmySectionButtonUpdate(b, mb);
            mb->setWidth(microW);
            mb->fitHeight();
            ww->addWidget(mb);

            ww->stackHorizontally(p);
            ww->fitContent();
            w->addWidget(ww);
            ww->align(eAlignment::right);

            w->fitHeight();
            if(scrollW) {
                scrollableW->addWidget(w);
                if(first) {
                    const int wh = w->height();
                    scrollW->setHeight(maxBanners*wh);
                    scrollW->initializeButtons();
                    first = false;
                }
            } else {
                inner->addWidget(w);
            }
        }

        if(scrollableW) {
            scrollableW->stackVertically();
            scrollableW->fitHeight();
            scrollW->clampDY();
        }
        inner->stackVertically();
        inner->fitHeight();
        const int ih = inner->height();
        setHeight(ih + 2*p);
        inner->move(p, p);
        addWidget(inner);
        stackVertically();
    }

    void initializeNavy(const std::vector<eBuilding*>& wharves) {
        setType(eFrameType::inner);
        const int p = padding();
        const auto rows = new eWidget(window());
        rows->setNoPadding();
        rows->setWidth(width() - 2*p);

        int count = 0;
        int visibleHeight = 0;
        for(const auto building : wharves) {
            if(building->deleteScheduled()) continue;
            const auto wharf = static_cast<eTriremeWharf*>(building);
            if(!wharf->hasTrireme()) continue;
            const auto row = new eWidget(window());
            row->setNoPadding();
            row->setWidth(rows->width() - p);

            const auto title = new eLabel(window());
            title->setNoPadding();
            title->setTinyFontSize();
            title->setText(wharf->triremeName() + " " + std::to_string(++count));
            title->fitContent();
            row->addWidget(title);

            int statusId = 35; // sailing
            const auto ship = wharf->trireme();
            if(wharf->abroad()) statusId = 40;
            else if(!wharf->enabled() || wharf->shutDown()) statusId = 33;
            else if(ship && ship->fighting()) statusId = 39;
            else if(wharf->isAtWharf()) statusId = 34;
            const auto status = new eLabel(window());
            status->setNoPadding();
            status->setTinyFontSize();
            status->setText(eLanguage::zeusText(51, statusId));
            status->fitContent();
            row->addWidget(status);
            status->align(eAlignment::right);
            row->fitHeight();
            rows->addWidget(row);
            if(count <= 6) visibleHeight += row->height();
        }

        if(!count) {
            rows->deleteLater();
            initialize("", {}, false);
            return;
        }
        rows->stackVertically();
        rows->fitHeight();
        eWidget* content = rows;
        if(count > 6) {
            const auto scroll = new eScrollWidget(window());
            scroll->resize(rows->width(), visibleHeight);
            scroll->setScrollArea(rows);
            scroll->initializeButtons();
            content = scroll;
        }
        addWidget(content);
        content->move(p, p);
        setHeight(content->height() + 2*p);
    }
};

void eMilitaryMoreInfoWidget::initialize(eGameBoard& board,
                                         const eCityId cid) {
    eInfoWidget::initialize("");

    mBoard = &board;

    const bool atlantean = board.atlantean(cid);

    const auto res = resolution();
    const int p = res.largePadding();
    const auto cw = addCentralWidget();

    const int ww = (cw->width() - p)/2;

    const auto leftW = new eWidget(window());
    leftW->setNoPadding();
    leftW->setWidth(ww);

    const auto citizenArmy = new eLabel(window());
    citizenArmy->setNoPadding();
    citizenArmy->setSmallFontSize();
    citizenArmy->setText(eLanguage::zeusText(51, 13));
    citizenArmy->fitContent();
    leftW->addWidget(citizenArmy);
    citizenArmy->align(eAlignment::hcenter);

    const auto& banners = board.banners(cid);

    std::vector<stdsptr<eSoldierBanner>> horsemenBanners;
    for(const auto& b : banners) {
        const auto type = b->type();
        if(type != eBannerType::horseman) continue;
        horsemenBanners.push_back(b);
    }

    std::vector<stdsptr<eSoldierBanner>> hopliteBanners;
    for(const auto& b : banners) {
        const auto type = b->type();
        if(type != eBannerType::hoplite) continue;
        hopliteBanners.push_back(b);
    }

    std::vector<stdsptr<eSoldierBanner>> rabbleBanners;
    for(const auto& b : banners) {
        const auto type = b->type();
        if(type != eBannerType::rockThrower) continue;
        rabbleBanners.push_back(b);
    }

    std::vector<stdsptr<eSoldierBanner>> mythicalBanners;
    for(const auto& b : banners) {
        const auto type = b->type();
        if(type != eBannerType::amazon &&
           type != eBannerType::aresWarrior) continue;
        mythicalBanners.push_back(b);
    }

    if(!horsemenBanners.empty()) {
        const auto horsemen = new eArmySection(window());
        horsemen->setWidth(ww);
        const auto title = atlantean ? eLanguage::zeusText(51, 86) :
                                       eLanguage::zeusText(51, 14);
        horsemen->initialize(title, horsemenBanners, atlantean);
        leftW->addWidget(horsemen);
    }

    if(!hopliteBanners.empty()) {
        const auto hoplites = new eArmySection(window());
        hoplites->setWidth(ww);
        const auto title = atlantean ? eLanguage::zeusText(51, 87) :
                                       eLanguage::zeusText(51, 15);
        hoplites->initialize(title, hopliteBanners, atlantean);
        leftW->addWidget(hoplites);
    }

    if(!rabbleBanners.empty()) {
        const auto rabble = new eArmySection(window());
        rabble->setWidth(ww);
        const auto title = atlantean ? eLanguage::zeusText(51, 88) :
                                       eLanguage::zeusText(51, 16);
        rabble->initialize(title, rabbleBanners, atlantean);
        leftW->addWidget(rabble);
    }

    leftW->stackVertically(p);
    leftW->fitHeight();
    cw->addWidget(leftW);

    const auto rightW = new eWidget(window());
    rightW->setNoPadding();
    rightW->setWidth(ww);

    const auto navyL = new eLabel(window());
    navyL->setNoPadding();
    navyL->setSmallFontSize();
    navyL->setText(eLanguage::zeusText(51, 32));
    navyL->fitContent();
    rightW->addWidget(navyL);
    navyL->align(eAlignment::hcenter);

    const auto navy = new eArmySection(window());
    navy->setWidth(ww);
    navy->initializeNavy(board.buildings(cid, eBuildingType::triremeWharf));
    rightW->addWidget(navy);

    const auto otherForesL = new eLabel(window());
    otherForesL->setNoPadding();
    otherForesL->setSmallFontSize();
    otherForesL->setText(eLanguage::zeusText(51, 54));
    otherForesL->fitContent();
    rightW->addWidget(otherForesL);
    otherForesL->align(eAlignment::hcenter);

    const auto mercenaries = new eArmySection(window());
    mercenaries->setWidth(ww);
    mercenaries->initialize(eLanguage::zeusText(51, 67),
                            {}, atlantean);
    rightW->addWidget(mercenaries);

    const auto mythical = new eArmySection(window());
    mythical->setWidth(ww);
    mythical->initialize(eLanguage::zeusText(51, 68),
                         mythicalBanners, atlantean);
    rightW->addWidget(mythical);

    rightW->stackVertically(p);
    rightW->fitHeight();
    cw->addWidget(rightW);
    rightW->align(eAlignment::right);

    setCloseAction([this]() {
        deleteLater();
    });
}
