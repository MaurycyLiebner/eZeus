#include "ehorseranchenclosure.h"

#include "textures/egametextures.h"

#include "characters/ehorse.h"
#include "characters/actions/eanimalaction.h"
#include "engine/egameboard.h"

#include "ehorseranch.h"

#include <algorithm>

eHorseRanchEnclosure::eHorseRanchEnclosure(eGameBoard& board,
                                           const eCityId cid) :
    eBuildingWithResource(board, eBuildingType::horseRanchEnclosure, 4, 4,
                          cid) {
    setEnabled(true);
}

eHorseRanchEnclosure::~eHorseRanchEnclosure() {
    for(const auto& h : mHorses) {
        h->kill();
    }
}

void eHorseRanchEnclosure::erase() {
    mRanch->eBuilding::erase();
    eBuilding::erase();
}

int eHorseRanchEnclosure::provide(const eProvide p, const int n) {
    mRanch->eEmployingBuilding::provide(p, n);
    return eBuildingWithResource::provide(p, n);
}

std::shared_ptr<eTexture> eHorseRanchEnclosure::getTexture(
        const eTileSize size) const {
    const int sizeId = static_cast<int>(size);
    auto& blds = eGameTextures::buildings();
    return blds[sizeId].fHorseRanchEnclosure;
}

std::vector<eOverlay> eHorseRanchEnclosure::getOverlays(
        const eTileSize size) const {
    const auto ct = centerTile();
    if(!ct) return {};
    const auto& rect = tileRect();
    const double midX = rect.x + rect.w/2.0;
    const double midY = rect.y + rect.h/2.0;
    // Rotate around the enclosure midpoint and keep the existing sprite offset.
    const double offsetX = midX - ct->x() - 0.5;
    const double offsetY = midY - ct->y() - 3.5;
    const auto dir = getBoard().direction();

    std::vector<eOverlay> os;
    for(const auto& h : mHorses) {
        if(!h->tile()) continue;
        const double dx = h->absX() - midX;
        const double dy = h->absY() - midY;
        double x = dx;
        double y = dy;
        switch(dir) {
        case eWorldDirection::N:
            break;
        case eWorldDirection::E:
            x = dy;
            y = -dx;
            break;
        case eWorldDirection::S:
            x = -dx;
            y = -dy;
            break;
        case eWorldDirection::W:
            x = -dy;
            y = dx;
            break;
        }
        auto& o = os.emplace_back();
        o.fTex = h->getTexture(size);
        o.fX = x + offsetX;
        o.fY = y + offsetY;
    }
    return os;
}

int eHorseRanchEnclosure::count(const eResourceType type) const {
    if(type == eResourceType::horse) return horseCount();
    return eBuildingWithResource::count(type);
}

int eHorseRanchEnclosure::take(const eResourceType type, const int count) {
    if(type == eResourceType::horse) {
        const int max = horseCount();
        const int t = std::min(max, count);
        for(int i = 0; i < t; i++) {
            takeHorse();
        }
        return t;
    }
    return eBuildingWithResource::take(type, count);
}

bool eHorseRanchEnclosure::spawnHorse() {
    if(mHorses.size() > 5) return false;
    const auto h = e::make_shared<eHorse>(getBoard());
    h->setBothCityIds(cityId());
    const auto tile = centerTile();
    h->changeTile(tile);
    const auto walkable = eWalkableObject::sCreateRanch();
    const int tx = tile->x();
    const int ty = tile->y();
    const auto a = e::make_shared<eAnimalAction>(
                       h.get(), tx, ty, walkable);
    a->setLayTime(500);
    a->setWalkTime(1000);
    h->setAction(a);
    mHorses.push_back(h);
    return true;
}

bool eHorseRanchEnclosure::takeHorse() {
    if(mHorses.empty()) return false;
    auto& h = mHorses.back();
    h->kill();
    mHorses.pop_back();
    return true;
}

void eHorseRanchEnclosure::setRanch(eHorseRanch* const ranch) {
    mRanch = ranch;
}

void eHorseRanchEnclosure::read(eReadStream& src) {
    eBuilding::read(src);

    int nh;
    src >> nh;
    for(int i = 0; i < nh; i++) {
        src.readCharacter(&getBoard(), [this](eCharacter* const c) {
            if(!c) return;
            mHorses.push_back(c->ref<eHorse>());
        });
    }
}

void eHorseRanchEnclosure::write(eWriteStream& dst) const {
    eBuilding::write(dst);

    dst << mHorses.size();
    for(const auto& h : mHorses) {
        dst.writeCharacter(h.get());
    }
}
