#ifndef EWORLDWIDGET_H
#define EWORLDWIDGET_H

#include "emainwidget.h"
#include "engine/egameboard.h"

#include "widgets/eenlistforcesdialog.h"

class eWorldMenu;
class eWorldMapWidget;
class eFramedButton;

class eWorldWidget : public eMainWidget {
public:
    using eMainWidget::eMainWidget;

    void initialize();

    void setBoard(eGameBoard* const board);
    void setWorldBoard(eWorldBoard* const board);

    void update();

    using eEnlistAction = eEnlistForcesDialog::eEnlistAction;
    void openEnlistForcesDialog(const eEnlistedForces& enlistable,
            const std::vector<eCityId>& cids,
            const std::vector<std::string>& cnames,
            const std::vector<eHeroType>& heroesAbroad,
            const eEnlistAction& action,
            const std::vector<eResourceType>& plunderResources = {});

    void openDialog(eWidget* const d) override;
protected:
    bool keyPressEvent(const eKeyPressEvent& e) override;
private:
    void openRequestDialog();
    void openFulfillDialog();
    void openGiftDialog();
    void setMap(const eWorldMap map);

    stdsptr<eWorldCity> mCity;
    eWorldMenu* mWM = nullptr;
    eWorldMapWidget* mWMW = nullptr;
    eWorldBoard* mWorldBoard = nullptr;
    eGameBoard* mBoard = nullptr;
    eFramedButton* mMapButton = nullptr;
    eFramedButton* mAddCityButton = nullptr;
    eFramedButton* mSettingsButton = nullptr;
};

#endif // EWORLDWIDGET_H
