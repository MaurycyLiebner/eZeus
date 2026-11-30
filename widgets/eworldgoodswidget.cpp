#include "eworldgoodswidget.h"

#include "elabel.h"
#include "ebutton.h"
#include "textures/egametextures.h"
#include "eworldgoodswidget.h"
#include "engine/egameboard.h"
#include "eframedbutton.h"
#include "eresourcebutton.h"
#include "evaluebutton.h"
#include "evectorhelpers.h"

#include "emainwindow.h"
#include "ecancelbutton.h"

#include "elanguage.h"

void eTradeTypesWidget::initialize() {
    setType(eFrameType::inner);
}

bool eTradeTypesWidget::setTrade(const ePlayerId pid,
                                const std::vector<eResourceTrade>& trade) {
    const auto uiScale = resolution().uiScale();
    int iRes;
    int mult;
    iResAndMult(iRes, mult);

    const int h = mult*12;

    while(!children().empty()) {
        children().back()->deleteLater();
    }
    int i = 0;
    for(const auto& t : trade) {
        if(t.fMax <= 0) continue;
        const auto w = new eWidget(window());
        w->setHeight(h);
        w->setX(h/2);
        w->setWidth(width() - h);
        w->setNoPadding();

        const auto icon = eResourceTypeHelpers::icon(uiScale, t.fType);
        const auto iconLabel = new eLabel(window());
        iconLabel->setNoPadding();
        iconLabel->setTexture(icon);
        iconLabel->fitContent();
        w->addWidget(iconLabel);
        iconLabel->align(eAlignment::vcenter | eAlignment::left);

        const auto name = eResourceTypeHelpers::typeName(t.fType);
        const auto nameLabel = new eLabel(name, window());
        nameLabel->setTinyFontSize();
        nameLabel->fitContent();
        w->addWidget(nameLabel);
        nameLabel->align(eAlignment::vcenter | eAlignment::left);
        nameLabel->setX(iconLabel->x() + iconLabel->width());

        const auto used = std::to_string(t.used(pid));
        const auto max = std::to_string(t.fMax);
        const auto str = used + "/" + max;
        const auto usedLabel = new eLabel(str, window());
        usedLabel->setTinyFontSize();
        usedLabel->fitContent();
        w->addWidget(usedLabel);
        usedLabel->align(eAlignment::vcenter | eAlignment::right);

        addWidget(w);
        w->setY(i*h);
        i++;
    }
    setHeight(i*h);
    return i > 0;
}

void eWorldTradeWidget::initialize(const std::string& name) {
    int iRes;
    int mult;
    iResAndMult(iRes, mult);

    setWidth(mult*75);

    mNameLabel = new eLabel(window());
    mNameLabel->setTinyPadding();
    mNameLabel->setSmallFontSize();
    mNameLabel->setText(name);
    mNameLabel->fitContent();
    addWidget(mNameLabel);
    mNameLabel->align(eAlignment::top | eAlignment::hcenter);

    mTradeTypesWidget = new eTradeTypesWidget(window());
    mTradeTypesWidget->setY(mNameLabel->height());
    mTradeTypesWidget->initialize();
    mTradeTypesWidget->setWidth(width());
    addWidget(mTradeTypesWidget);

    setNoPadding();
    fitContent();
}

void eWorldTradeWidget::setName(const std::string &name) {
    mNameLabel->setText(name);
    mNameLabel->fitContent();
    mNameLabel->align(eAlignment::top | eAlignment::hcenter);
}

bool eWorldTradeWidget::setTrade(const ePlayerId pid,
                                const std::vector<eResourceTrade>& trade) {
    const bool hasTrade = mTradeTypesWidget->setTrade(pid, trade);
    fitContent();
    return hasTrade;
}

void eWorldGoodsWidget::initialize() {
    int iRes;
    int mult;
    iResAndMult(iRes, mult);
    const auto& intrfc = eGameTextures::interface();
    const auto& coll = intrfc[iRes];

    mGoodsLabel = new eLabel(window());
    mGoodsLabel->setSmallFontSize();
    mGoodsLabel->setTinyPadding();
    const auto goodsStr = eLanguage::zeusText(47, 6);
    mGoodsLabel->setText(goodsStr);
    mGoodsLabel->fitContent();
    addWidget(mGoodsLabel);
    mGoodsLabel->align(eAlignment::top | eAlignment::hcenter);

    mOrdersButton = eButton::sCreate(coll.fWorldSmallButton, window(), this);

    const auto ordersStr = eLanguage::zeusText(47, 7);
    const auto ordersTxt = new eLabel(ordersStr, window());
    ordersTxt->setSmallFontSize();
    ordersTxt->fitContent();
    mOrdersButton->addWidget(ordersTxt);
    ordersTxt->align(eAlignment::center);
    mOrdersButton->align(eAlignment::hcenter);
    mOrdersButton->setY(mGoodsLabel->y() + mGoodsLabel->height());

    mBuysWidget = new eWorldTradeWidget(window());
    mBuysWidget->initialize(eLanguage::zeusText(47, 1));
    addWidget(mBuysWidget);

    mSellsWidget = new eWorldTradeWidget(window());
    mSellsWidget->initialize(eLanguage::zeusText(47, 2));
    addWidget(mSellsWidget);

    updateTradeY();
}

void eWorldGoodsWidget::setCity(const stdsptr<eWorldCity>& c) {
    const std::vector<eResourceTrade> empty;
    const bool currentCity = c && c->isCurrentCity();
    const bool hasBuys = mBuysWidget->setTrade(mPid, c ? c->buys() : empty);
    const bool hasSells = mSellsWidget->setTrade(mPid, c ? c->sells() : empty);
    mBuysWidget->setVisible(hasBuys && !currentCity);
    mSellsWidget->setVisible(hasSells && !currentCity);
    const bool showGoods = (hasBuys || hasSells) && !currentCity;
    mGoodsLabel->setVisible(showGoods);
    mOrdersButton->setVisible(showGoods);
    updateTradeY();

    if(c) {
        if(c->isRival()) {
            mBuysWidget->setName(eLanguage::zeusText(47, 3));
            mSellsWidget->setName(eLanguage::zeusText(47, 4));
        } else {
            mBuysWidget->setName(eLanguage::zeusText(47, 1));
            mSellsWidget->setName(eLanguage::zeusText(47, 2));
        }
    }
}

void eWorldGoodsWidget::updateTradeY() const {
    const int sellsHeight = mSellsWidget->visible() ? mSellsWidget->height() : 0;
    mSellsWidget->setY(height() - sellsHeight);
    mBuysWidget->setY(mSellsWidget->y() - mBuysWidget->height());
}
