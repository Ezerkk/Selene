#include "about_tab.hpp"
#include <fmt/core.h>

#include <utility>

#ifdef __SWITCH__
#include <switch.h>
#endif

using namespace brls;

#ifdef SELENE_BUILD
// The console browser runs inside a call that only returns when it closes, on
// the thread that draws the UI, so a browser that hangs freezes the whole app.
// A QR code opens the link on the phone instead.
static void openLink(const std::string& url, const std::string& qrImage) {
    Style style = Application::getStyle();

    auto* hint = new Label();
    hint->setText("selene/link_scan"_i18n);
    hint->setFontSize(style["brls/dialog/fontSize"]);
    hint->setHorizontalAlign(HorizontalAlign::CENTER);
    hint->setMarginBottom(20);

    auto* code = new Image();
    code->setSize(Size(330, 330));
    code->setScalingType(ImageScalingType::FIT);
    code->setImageFromRes(qrImage);

    auto* address = new Label();
    address->setText(url);
    address->setFontSize(16);
    address->setHorizontalAlign(HorizontalAlign::CENTER);
    address->setMarginTop(16);

    auto* box = new Box(Axis::COLUMN);
    box->setAlignItems(AlignItems::CENTER);
    box->setPadding(28);
    box->addView(hint);
    box->addView(code);
    box->addView(address);

    auto* dialog = new Dialog(box);
    dialog->addButton("common/close"_i18n, [] {});
    dialog->open();
}
#else
static void openLink(const std::string& url, const std::string&) {
    Application::getPlatform()->openBrowser(url);
}
#endif

AboutTab::AboutTab() {
    this->inflateFromXMLRes("xml/tabs/about.xml");

    ThemeVariant variant = Application::getThemeVariant();
    std::string themePart =
        variant == brls::ThemeVariant::DARK ? "_dark" : "_light";

#ifdef SELENE_BUILD
    std::string subtitle = fmt::format(fmt::runtime("selene/version"_i18n), SELENE_VERSION);
    versionLabel->setSubtitle(subtitle);
    basedOnLabel->setText(
        fmt::format(fmt::runtime("selene/based_on"_i18n), SELENE_UPSTREAM_BASE));

    std::string githubLink = "https://github.com/Ezerkk/Selene";
    github->addGestureRecognizer(new TapGestureRecognizer(github));
    github->title->setText("selene/link_github"_i18n);
#else
    std::string subtitle = fmt::format(fmt::runtime("about/version"_i18n), APP_VERSION);
    versionLabel->setSubtitle(subtitle);
    basedOnLabel->setVisibility(brls::Visibility::GONE);

    std::string githubLink = "https://github.com/XITRIX/Moonlight-Switch";
    github->addGestureRecognizer(new TapGestureRecognizer(github));
    github->title->setText("about/link_github"_i18n);
#endif
    github->subtitle->setText(githubLink);
    github->image->setImageFromRes("img/links/github" + themePart + ".png");
    github->registerClickAction([githubLink](View* view) {
        openLink(githubLink, "img/links/qr_github.png");
        return true;
    });

#ifdef SELENE_BUILD
    std::string supportLink = "https://livepix.gg/ezerkk";
    support->title->setText("selene/link_livepix"_i18n);
    support->image->setImageFromRes("img/links/livepix.png");
#else
    std::string supportLink = "https://www.patreon.com/xitrix";
    support->title->setText("about/link_patreon"_i18n);
    support->image->setImageFromRes("img/links/patreon.png");
#endif
    support->addGestureRecognizer(new TapGestureRecognizer(support));
    support->subtitle->setText(supportLink);
    support->registerClickAction([supportLink](View* view) {
        openLink(supportLink, "img/links/qr_livepix.png");
        return true;
    });

    std::string gbatempLink =
        "https://gbatemp.net/threads/"
        "moonlight-switch-nvidia-game-stream-client.591408/";
    gbatemp->addGestureRecognizer(new TapGestureRecognizer(gbatemp));
    gbatemp->title->setText("about/link_gbatemp"_i18n);
    gbatemp->subtitle->setText(gbatempLink);
    gbatemp->image->setImageFromRes("img/links/gbatemp.png");
    gbatemp->registerClickAction([gbatempLink](View* view) {
        openLink(gbatempLink, "img/links/qr_gbatemp.png");
        return true;
    });
}

brls::View* AboutTab::create() { return new AboutTab(); }
