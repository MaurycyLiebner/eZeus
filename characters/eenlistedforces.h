#ifndef EENLISTEDFORCES_H
#define EENLISTEDFORCES_H

#include "characters/esoldierbanner.h"
#include "characters/heroes/ehero.h"
#include "engine/eworldcity.h"

class eTriremeWharf;

struct eEnlistedForces {
    std::vector<stdsptr<eSoldierBanner>> fSoldiers;
    std::vector<stdptr<eTriremeWharf>> fTriremes;
    std::vector<std::pair<eCityId, eHeroType>> fHeroes;
    std::vector<stdsptr<eWorldCity>> fAllies;
    bool fAres = false;
    eCityId fAresCity;

    std::map<eCityId, eEnlistedForces> splitIntoCities() const;

    void read(eGameBoard& board,
              eReadStream& src);
    void write(eWriteStream& dst) const;

    void clear();

    void add(const eEnlistedForces& o);

    int strength() const;
    void kill(const double killFrac) const;

    int count() const;
};

#endif // EENLISTEDFORCES_H
