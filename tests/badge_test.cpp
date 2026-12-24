/*
    SPDX-FileCopyrightText: 2026 Grzegorz Malinowski
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "badgehelper.h"
#include "shortcutleaderhelper.h"
#include <QGuiApplication>
#undef NDEBUG
#include <cassert>
#include <iostream>

using OutlineBadge::findNextAvailableLetter;
using OutlineBadge::renderBadgeImage;
using OutlineBadge::computeBadgeRect;
using OutlineBadge::generateRandomMarkColor;
using OutlineBadge::renderOffscreenTargetPill;
using OutlineBadge::contrastingTextColor;

void testOffscreenTargetPill()
{
    QImage pill = renderOffscreenTargetPill(QLatin1Char('A'), QColor(231, 76, 60), Qt::white, QStringLiteral("Desktop 2"), QStringLiteral("Firefox"), 28, 1.0);
    assert(!pill.isNull());
    assert(pill.width() > 50);
    assert(pill.height() > 30);

    // Empty caption
    QImage pillNoCap = renderOffscreenTargetPill(QLatin1Char('M'), QColor(52, 152, 219), Qt::white, QStringLiteral("Minimized"), QString(), 28, 1.0);
    assert(!pillNoCap.isNull());

    // Covered window pill ("Schowane" / "Covered")
    QImage pillCoveredPl = renderOffscreenTargetPill(QLatin1Char('C'), QColor(46, 204, 113), Qt::black, QStringLiteral("Schowane"), QStringLiteral("Dolphin"), 28, 1.0);
    assert(!pillCoveredPl.isNull());
    assert(pillCoveredPl.width() > 50);
    assert(pillCoveredPl.height() > 30);

    QImage pillCoveredEn = renderOffscreenTargetPill(QLatin1Char('D'), QColor(155, 89, 182), Qt::white, QStringLiteral("Covered"), QStringLiteral("Kate Editor"), 28, 1.0);
    assert(!pillCoveredEn.isNull());
    assert(pillCoveredEn.width() > 50);
    assert(pillCoveredEn.height() > 30);

    // Pill with custom label
    QImage pillWithLabel = renderOffscreenTargetPill(QLatin1Char('B'), QColor(231, 76, 60), Qt::white, QStringLiteral("Pulpit 1"), QStringLiteral("bash"), 28, 1.0, QStringLiteral("Backend"));
    assert(!pillWithLabel.isNull());
    assert(pillWithLabel.width() > 60);
    assert(pillWithLabel.height() > 30);

    // Pill with long custom label (eliding check)
    QImage pillLongLabel = renderOffscreenTargetPill(QLatin1Char('Z'), QColor(52, 152, 219), Qt::white, QStringLiteral("Schowane"), QStringLiteral("Super Long Process Name"), 28, 1.0, QStringLiteral("Very Long Custom Label Exceeding Normal Width"));
    assert(!pillLongLabel.isNull());
    assert(pillLongLabel.width() > 100);
}

void testRandomMarkColor()
{
    // Generates a valid color with empty used list
    QColor c1 = generateRandomMarkColor({});
    assert(c1.isValid());
    assert(c1.alpha() == 255);

    // If one color is used, picks another
    QColor c2 = generateRandomMarkColor({c1});
    assert(c2.isValid());
    assert(c2 != c1);

    // When palette is fully exhausted, fallback HSV generates valid bright color
    QList<QColor> fullList;
    for (int i = 0; i < 20; ++i) {
        fullList.append(generateRandomMarkColor(fullList));
    }
    assert(fullList.size() == 20);
    for (const QColor &c : fullList) {
        assert(c.isValid());
    }
}

void testLetterAllocation()
{
    // Empty list gives first preferred letter ('A')
    assert(findNextAvailableLetter({}) == QLatin1Char('A'));

    // If 'A' is used, gives 'S'
    assert(findNextAvailableLetter({QLatin1Char('A')}) == QLatin1Char('S'));

    // Case insensitivity
    assert(findNextAvailableLetter({QLatin1Char('a'), QLatin1Char('s')}) == QLatin1Char('D'));
}

void testBadgeRendering()
{
    // Default size (28) normal badge
    QImage normalBadge = renderBadgeImage(QLatin1Char('T'), QColor(231, 76, 60), Qt::white, false, 28, 1.0);
    assert(!normalBadge.isNull());
    assert(normalBadge.width() == 38);
    assert(normalBadge.height() == 28);

    // Custom size (20)
    QImage compactBadge = renderBadgeImage(QLatin1Char('A'), QColor(50, 50, 50), Qt::white, false, 20, 1.0);
    assert(!compactBadge.isNull());
    assert(compactBadge.width() == 27);
    assert(compactBadge.height() == 20);

    // Jump mode badge scaled
    QImage jumpBadge = renderBadgeImage(QLatin1Char('F'), QColor(25, 25, 30), QColor(241, 196, 15), true, 28, 2.0);
    assert(!jumpBadge.isNull());
    assert(jumpBadge.width() == 94);
    assert(jumpBadge.height() == 70);

    // Normal badge with custom label
    QImage labeledBadge = renderBadgeImage(QLatin1Char('A'), QColor(231, 76, 60), Qt::white, false, 28, 1.0, QStringLiteral("Backend"));
    assert(!labeledBadge.isNull());
    assert(labeledBadge.width() > 38);
    assert(labeledBadge.height() == 28);

    // computeBadgeWidth tests
    assert(qRound(OutlineBadge::computeBadgeWidth(28)) == qRound(28 * 1.35));
    assert(OutlineBadge::computeBadgeWidth(28, QStringLiteral("Backend")) > 38);
}

void testBadgePositioning()
{
    const QRectF geo(100, 200, 800, 600);
    const qreal bw = 38;
    const qreal bh = 28;
    const qreal margin = 12;

    // Top-Left (0)
    QRectF r0 = computeBadgeRect(geo, 0, bw, bh, margin);
    assert(r0 == QRectF(112, 212, bw, bh));

    // Top (1)
    QRectF r1 = computeBadgeRect(geo, 1, bw, bh, margin);
    assert(r1 == QRectF(100 + (800 - bw) / 2.0, 212, bw, bh));

    // Top-Right (2)
    QRectF r2 = computeBadgeRect(geo, 2, bw, bh, margin);
    assert(r2 == QRectF(900 - margin - bw, 212, bw, bh));

    // Left (3)
    QRectF r3 = computeBadgeRect(geo, 3, bw, bh, margin);
    assert(r3 == QRectF(112, 200 + (600 - bh) / 2.0, bw, bh));

    // Center (4)
    QRectF r4 = computeBadgeRect(geo, 4, bw, bh, margin);
    assert(r4 == QRectF(100 + (800 - bw) / 2.0, 200 + (600 - bh) / 2.0, bw, bh));

    // Right (5)
    QRectF r5 = computeBadgeRect(geo, 5, bw, bh, margin);
    assert(r5 == QRectF(900 - margin - bw, 200 + (600 - bh) / 2.0, bw, bh));

    // Bottom-Left (6)
    QRectF r6 = computeBadgeRect(geo, 6, bw, bh, margin);
    assert(r6 == QRectF(112, 800 - margin - bh, bw, bh));

    // Bottom (7)
    QRectF r7 = computeBadgeRect(geo, 7, bw, bh, margin);
    assert(r7 == QRectF(100 + (800 - bw) / 2.0, 800 - margin - bh, bw, bh));

    // Bottom-Right (8)
    QRectF r8 = computeBadgeRect(geo, 8, bw, bh, margin);
    assert(r8 == QRectF(900 - margin - bw, 800 - margin - bh, bw, bh));

    // Clamping test when window is small
    const QRectF smallGeo(50, 50, 40, 30);
    QRectF smallR = computeBadgeRect(smallGeo, 2, 38, 28, 50);
    assert(smallR.left() >= smallGeo.left());
    assert(smallR.right() <= smallGeo.right());
}

void testContrastCalculation()
{
    // Dark backgrounds must produce white text (Qt::white)
    assert(contrastingTextColor(QColor(0, 0, 0)) == Qt::white);
    assert(contrastingTextColor(QColor(35, 38, 41, 235)) == Qt::white); // default jump badge background
    assert(contrastingTextColor(QColor(QStringLiteral("#e74c3c"))) == Qt::white); // Crimson Red
    assert(contrastingTextColor(QColor(QStringLiteral("#5f27cd"))) == Qt::white); // Deep Violet
    assert(contrastingTextColor(QColor(QStringLiteral("#3498db"))) == Qt::white); // Sky Blue
    assert(contrastingTextColor(QColor(QStringLiteral("#9b59b6"))) == Qt::white); // Amethyst Purple

    // Light backgrounds must produce black text (Qt::black)
    assert(contrastingTextColor(QColor(255, 255, 255)) == Qt::black);
    assert(contrastingTextColor(QColor(QStringLiteral("#f1c40f"))) == Qt::black); // Sunflower Yellow
    assert(contrastingTextColor(QColor(QStringLiteral("#feca57"))) == Qt::black); // Warm Yellow
    assert(contrastingTextColor(QColor(QStringLiteral("#00d2d3"))) == Qt::black); // Cyan
    assert(contrastingTextColor(QColor(QStringLiteral("#1dd1a1"))) == Qt::black); // Bright Teal
    assert(contrastingTextColor(QColor(QStringLiteral("#2ecc71"))) == Qt::black); // Emerald Green
    assert(contrastingTextColor(QColor(220, 220, 220)) == Qt::black); // Light Gray

    // Automatic contrast fallback in renderBadgeImage when textColor is omitted
    QImage autoLight = renderBadgeImage(QLatin1Char('Y'), QColor(QStringLiteral("#f1c40f")));
    assert(!autoLight.isNull());
    QImage autoDark = renderBadgeImage(QLatin1Char('Z'), QColor(QStringLiteral("#232629")));
    assert(!autoDark.isNull());
}

void testSmartAccentExtraction()
{
    using OutlineBadge::extractSmartAccentFromImage;

    // 1. Pure blue icon image (like Dolphin)
    QImage blueImg(32, 32, QImage::Format_RGBA8888);
    blueImg.fill(QColor(29, 153, 243));
    QColor blueAccent = extractSmartAccentFromImage(blueImg);
    assert(blueAccent.isValid());
    assert(blueAccent.hue() >= 190 && blueAccent.hue() <= 220);
    assert(blueAccent.saturationF() > 0.60);

    // 2. Pure green icon image (like Spotify)
    QImage greenImg(32, 32, QImage::Format_RGBA8888);
    greenImg.fill(QColor(46, 204, 113));
    QColor greenAccent = extractSmartAccentFromImage(greenImg);
    assert(greenAccent.isValid());
    assert(greenAccent.hue() >= 130 && greenAccent.hue() <= 160);
    assert(greenAccent.saturationF() > 0.50);

    // 3. Null image returns invalid QColor
    QImage nullImg;
    QColor nullAccent = extractSmartAccentFromImage(nullImg);
    assert(!nullAccent.isValid());
}

void testComputeHudPillPositions()
{
    using OutlineBadge::computeHudPillPositions;

    const QRectF screen(0, 0, 1920, 1080);

    // 1. Empty list
    assert(computeHudPillPositions({}, screen).isEmpty());

    // 2. Single pill, bottom (default hudPosition = 0)
    QList<QSizeF> singlePill = { QSizeF(200, 36) };
    QList<QRectF> rBottom = computeHudPillPositions(singlePill, screen, 0, 24.0, 12.0);
    assert(rBottom.size() == 1);
    assert(qFuzzyCompare(rBottom[0].left(), (1920.0 - 200.0) / 2.0));
    assert(qFuzzyCompare(rBottom[0].top(), 1080.0 - 24.0 - 36.0));
    assert(qFuzzyCompare(rBottom[0].width(), 200.0));
    assert(qFuzzyCompare(rBottom[0].height(), 36.0));

    // 3. Single pill, top (hudPosition = 1)
    QList<QRectF> rTop = computeHudPillPositions(singlePill, screen, 1, 24.0, 12.0);
    assert(rTop.size() == 1);
    assert(qFuzzyCompare(rTop[0].left(), (1920.0 - 200.0) / 2.0));
    assert(qFuzzyCompare(rTop[0].top(), 24.0));

    // 4. Single pill, left (hudPosition = 2)
    QList<QRectF> rLeft = computeHudPillPositions(singlePill, screen, 2, 24.0, 12.0);
    assert(rLeft.size() == 1);
    assert(qFuzzyCompare(rLeft[0].left(), 24.0));
    assert(qFuzzyCompare(rLeft[0].top(), (1080.0 - 36.0) / 2.0));

    // 5. Single pill, right (hudPosition = 3)
    QList<QRectF> rRight = computeHudPillPositions(singlePill, screen, 3, 24.0, 12.0);
    assert(rRight.size() == 1);
    assert(qFuzzyCompare(rRight[0].left(), 1920.0 - 24.0 - 200.0));
    assert(qFuzzyCompare(rRight[0].top(), (1080.0 - 36.0) / 2.0));

    // 6. Multi-row wrapping at bottom on smaller screen
    // screen 500x500, margin 20 -> availWidth 460
    // 3 pills of width 200, gap 10 -> row 1 has 2 pills (200 + 10 + 200 = 410), row 2 has 1 pill (200)
    QRectF smallScreen(0, 0, 500, 500);
    QList<QSizeF> threePills = { QSizeF(200, 30), QSizeF(200, 30), QSizeF(200, 30) };
    QList<QRectF> rWrapBottom = computeHudPillPositions(threePills, smallScreen, 0, 20.0, 10.0);
    assert(rWrapBottom.size() == 3);
    // Cluster height = 30 + 10 + 30 = 70. rowY = 500 - 20 - 70 = 410.
    // Row 1 centered: startX = (500 - 410) / 2 = 45.
    assert(qFuzzyCompare(rWrapBottom[0].left(), 45.0));
    assert(qFuzzyCompare(rWrapBottom[0].top(), 410.0));
    assert(qFuzzyCompare(rWrapBottom[1].left(), 255.0));
    assert(qFuzzyCompare(rWrapBottom[1].top(), 410.0));
    // Row 2 centered: startX = (500 - 200) / 2 = 150.
    assert(qFuzzyCompare(rWrapBottom[2].left(), 150.0));
    assert(qFuzzyCompare(rWrapBottom[2].top(), 450.0));

    // 7. Multi-column wrapping at left with varying widths (left-aligned)
    // screen 500x500, margin 20 -> availHeight 460
    // 3 pills of height 200, varying widths (100, 50, 80), gap 10
    // col 1 has 2 pills (height 410, maxWidth 100), col 2 has 1 pill (height 200, maxWidth 80)
    QList<QSizeF> threeTallPills = { QSizeF(100, 200), QSizeF(50, 200), QSizeF(80, 200) };
    QList<QRectF> rWrapLeft = computeHudPillPositions(threeTallPills, smallScreen, 2, 20.0, 10.0);
    assert(rWrapLeft.size() == 3);
    // Col 1 centered vertically: startY = (500 - 410) / 2 = 45. colX = 20.
    // Both pills 0 and 1 must be strictly left-aligned at colX = 20.0!
    assert(qFuzzyCompare(rWrapLeft[0].left(), 20.0));
    assert(qFuzzyCompare(rWrapLeft[0].top(), 45.0));
    assert(qFuzzyCompare(rWrapLeft[0].width(), 100.0));
    assert(qFuzzyCompare(rWrapLeft[1].left(), 20.0)); // Left-aligned, NOT centered at 20 + (100-50)/2 = 45
    assert(qFuzzyCompare(rWrapLeft[1].top(), 255.0));
    assert(qFuzzyCompare(rWrapLeft[1].width(), 50.0));
    // Col 2 centered vertically: startY = (500 - 200) / 2 = 150. colX = 20 + 100 + 10 = 130.
    assert(qFuzzyCompare(rWrapLeft[2].left(), 130.0));
    assert(qFuzzyCompare(rWrapLeft[2].top(), 150.0));
    assert(qFuzzyCompare(rWrapLeft[2].width(), 80.0));

    // 8. Multi-pill in row with varying heights in Top (hudPosition = 1) and Bottom (0) -> all pills strictly TOP-ALIGNED at rowY
    QList<QSizeF> varyingHeightPills = { QSizeF(150, 180), QSizeF(140, 120), QSizeF(160, 90) };
    QList<QRectF> rVaryingTop = computeHudPillPositions(varyingHeightPills, screen, 1, 24.0, 12.0);
    assert(rVaryingTop.size() == 3);
    assert(qFuzzyCompare(rVaryingTop[0].top(), 24.0));
    assert(qFuzzyCompare(rVaryingTop[1].top(), 24.0)); // Strictly top-aligned, NOT centered at 24 + (180-120)/2 = 54
    assert(qFuzzyCompare(rVaryingTop[2].top(), 24.0)); // Strictly top-aligned, NOT centered at 24 + (180-90)/2 = 69

    QList<QRectF> rVaryingBottom = computeHudPillPositions(varyingHeightPills, screen, 0, 24.0, 12.0);
    assert(rVaryingBottom.size() == 3);
    const qreal bottomRowY = 1080.0 - 24.0 - 180.0;
    assert(qFuzzyCompare(rVaryingBottom[0].top(), bottomRowY));
    assert(qFuzzyCompare(rVaryingBottom[1].top(), bottomRowY)); // Strictly top-aligned in bottom layout
    assert(qFuzzyCompare(rVaryingBottom[2].top(), bottomRowY));
}

void testIconAndThumbnailBadges()
{
    // 1. computeBadgeWidth checks
    const qreal baseW = OutlineBadge::computeBadgeWidth(28);
    const qreal withIconW = OutlineBadge::computeBadgeWidth(28, QString(), true, false);
    const qreal withThumbW = OutlineBadge::computeBadgeWidth(28, QString(), false, true);
    const qreal withBothW = OutlineBadge::computeBadgeWidth(28, QString(), true, true);
    const qreal withAllW = OutlineBadge::computeBadgeWidth(28, QStringLiteral("Terminal"), true, true);

    assert(baseW == 38);
    assert(withIconW > baseW);
    assert(withThumbW > baseW);
    assert(withBothW > withIconW);
    assert(withBothW > withThumbW);
    assert(withAllW > withBothW);

    // Create a dummy QIcon
    QPixmap iconPix(32, 32);
    iconPix.fill(QColor(52, 152, 219));
    QIcon testIcon(iconPix);

    // Create a dummy window thumbnail QImage
    QImage testThumb(160, 100, QImage::Format_RGBA8888);
    testThumb.fill(QColor(46, 204, 113));

    // 2. renderBadgeImage checks
    QImage normalBadge = renderBadgeImage(QLatin1Char('A'), QColor(35, 38, 41), Qt::white, false, 28, 1.0);
    assert(!normalBadge.isNull());
    assert(normalBadge.width() == 38);

    QImage iconBadge = renderBadgeImage(QLatin1Char('A'), QColor(35, 38, 41), Qt::white, false, 28, 1.0,
                                        QString(), true, testIcon, false, QImage());
    assert(!iconBadge.isNull());
    assert(iconBadge.width() > normalBadge.width());

    QImage thumbBadge = renderBadgeImage(QLatin1Char('A'), QColor(35, 38, 41), Qt::white, false, 28, 1.0,
                                         QString(), false, QIcon(), true, testThumb);
    assert(!thumbBadge.isNull());
    assert(thumbBadge.width() > normalBadge.width());

    QImage combinedBadge = renderBadgeImage(QLatin1Char('A'), QColor(35, 38, 41), Qt::white, false, 28, 1.0,
                                           QStringLiteral("Web"), true, testIcon, true, testThumb);
    assert(!combinedBadge.isNull());
    assert(combinedBadge.width() > iconBadge.width());
    assert(combinedBadge.width() > thumbBadge.width());

    // 3. renderOffscreenTargetPill checks (Top/Bottom puts thumbnail underneath badges)
    QImage normalPill = renderOffscreenTargetPill(QLatin1Char('F'), QColor(231, 76, 60), Qt::white,
                                                 QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 28, 1.0);
    assert(!normalPill.isNull());

    QImage iconPill = renderOffscreenTargetPill(QLatin1Char('F'), QColor(231, 76, 60), Qt::white,
                                               QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 28, 1.0,
                                               QString(), true, testIcon, false, QImage());
    assert(!iconPill.isNull());
    assert(iconPill.width() > normalPill.width());

    // Top/Bottom (default hudPosition=0): thumbnail is placed UNDER the badge, so height increases
    QImage thumbPill = renderOffscreenTargetPill(QLatin1Char('F'), QColor(231, 76, 60), Qt::white,
                                                QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 28, 1.0,
                                                QString(), false, QIcon(), true, testThumb);
    assert(!thumbPill.isNull());
    assert(thumbPill.height() > normalPill.height());

    QImage bothPill = renderOffscreenTargetPill(QLatin1Char('F'), QColor(231, 76, 60), Qt::white,
                                               QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 28, 1.0,
                                               QStringLiteral("Browser"), true, testIcon, true, testThumb);
    assert(!bothPill.isNull());
    assert(bothPill.height() > normalPill.height());

    // Left/Right mode (hudPosition=2): thumbnail is side-by-side, icon is at the very end
    OutlineBadge::BadgeConfig cfgSide;
    cfgSide.hudPosition = 2; // Left
    cfgSide.showThumbnail = true;
    cfgSide.showIcon = true;
    QImage sidePill = renderOffscreenTargetPill(cfgSide, QLatin1Char('F'), QColor(231, 76, 60), Qt::white,
                                               QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 28, 1.0,
                                               QStringLiteral("Browser"), testIcon, testThumb);
    assert(!sidePill.isNull());
    assert(sidePill.width() > normalPill.width());
}

void testBadgeConfigAndStyling()
{
    OutlineBadge::BadgeConfig cfg;
    assert(cfg.windowBadgeSize == 28);
    assert(cfg.jumpBadgeSize == 34);
    assert(cfg.hudBadgeSize == 44);
    assert(cfg.iconSize == 20);
    assert(cfg.thumbnailWidth == 56);
    assert(cfg.thumbnailHeight == 32);
    assert(cfg.cornerRadius == 6);
    assert(cfg.opacityPercent == 92);

    // Custom sizing
    cfg.windowBadgeSize = 32;
    cfg.jumpBadgeSize = 48;
    cfg.hudBadgeSize = 44;
    cfg.iconSize = 24;
    cfg.thumbnailWidth = 72;
    cfg.thumbnailHeight = 40;

    QImage winBadge = renderBadgeImage(cfg, QLatin1Char('W'), QColor(41, 128, 185), Qt::white, false);
    assert(!winBadge.isNull());
    assert(winBadge.height() == 32);

    QImage jumpBadge = renderBadgeImage(cfg, QLatin1Char('J'), QColor(39, 174, 96), Qt::white, true);
    assert(!jumpBadge.isNull());
    assert(jumpBadge.height() == 48);

    // Custom appearance & colors
    cfg.defaultBgColor = QColor(45, 52, 54);
    cfg.cornerRadius = 0; // Sharp rectangle
    cfg.opacityPercent = 75;
    cfg.letterColor = QColor(255, 235, 59);
    cfg.labelUnmarkedColor = QColor(255, 87, 34);
    cfg.letterFontFamily = QStringLiteral("monospace");
    cfg.letterFontSize = 16;
    cfg.labelFontFamily = QStringLiteral("sans-serif");
    cfg.labelFontSize = 12;

    QImage customBadge = renderBadgeImage(cfg, QLatin1Char('M'), QColor(), QColor(), false, 0, 1.0, QStringLiteral("Custom"));
    assert(!customBadge.isNull());
    assert(customBadge.height() == 32);
    assert(customBadge.width() > winBadge.width());

    // Offscreen HUD pill with BadgeConfig
    cfg.captionColor = QColor(236, 240, 241);
    cfg.locationColor = QColor(241, 196, 15);
    cfg.captionFontFamily = QStringLiteral("sans-serif");
    cfg.captionFontSize = 13;
    cfg.locationFontFamily = QStringLiteral("sans-serif");
    cfg.locationFontSize = 11;

    QImage hudPill = renderOffscreenTargetPill(cfg, QLatin1Char('H'), QColor(), QColor(),
                                             QStringLiteral("Desktop 3"), QStringLiteral("Dolphin File Manager"),
                                             0, 1.0, QStringLiteral("Files"));
    assert(!hudPill.isNull());
    assert(hudPill.height() >= 44);
}

void testAutoContrastTypography()
{
    // Luminance contrast rules:
    // Bright yellow (#f1c40f) -> Black text
    assert(contrastingTextColor(QColor(QStringLiteral("#f1c40f"))) == Qt::black);
    // Pure white (#ffffff) -> Black text
    assert(contrastingTextColor(QColor(QStringLiteral("#ffffff"))) == Qt::black);
    // Bright cyan (#00d2d3) -> Black text
    assert(contrastingTextColor(QColor(QStringLiteral("#00d2d3"))) == Qt::black);

    // Dark charcoal (#232629) -> White text
    assert(contrastingTextColor(QColor(QStringLiteral("#232629"))) == Qt::white);
    // Deep midnight blue (#1b263b) -> White text
    assert(contrastingTextColor(QColor(QStringLiteral("#1b263b"))) == Qt::white);

    OutlineBadge::BadgeConfig cfg;
    cfg.letterColorAuto = true;
    cfg.labelColorAuto = true;
    cfg.captionColorAuto = true;
    cfg.locationColorAuto = true;

    // Render badge with Auto contrast on bright yellow background
    QImage yellowBadge = renderBadgeImage(cfg, QLatin1Char('A'), QColor(QStringLiteral("#f1c40f")), QColor(), false, 28, 1.0, QStringLiteral("Test"));
    assert(!yellowBadge.isNull());
    // Sample center of letter area: text drawn in black on yellow background
    bool foundDarkPixel = false;
    for (int y = 5; y < yellowBadge.height() - 5; ++y) {
        for (int x = 5; x < 25; ++x) {
            const QColor pCol = yellowBadge.pixelColor(x, y);
            if (pCol.red() < 60 && pCol.green() < 60 && pCol.blue() < 60 && pCol.alpha() > 200) {
                foundDarkPixel = true;
                break;
            }
        }
        if (foundDarkPixel) break;
    }
    assert(foundDarkPixel);

    // Disable auto contrast and set explicit pink letter
    cfg.letterColorAuto = false;
    cfg.letterColor = QColor(QStringLiteral("#ff3366"));
    QImage customColBadge = renderBadgeImage(cfg, QLatin1Char('B'), QColor(QStringLiteral("#232629")), QColor(), false, 28, 1.0);
    assert(!customColBadge.isNull());

    // Contrast safeguard test (Retro CRT Amber issue prevention):
    // When letter color is amber (#ffb000), but badge background is ALSO amber (#ffb000, e.g. recent window),
    // the system MUST NOT draw amber-on-amber (zero contrast). It must automatically fall back to dark/black text.
    assert(OutlineBadge::contrastRatio(QColor(QStringLiteral("#ffb000")), QColor(QStringLiteral("#ffb000"))) < 1.05);
    assert(OutlineBadge::contrastRatio(QColor(QStringLiteral("#ffb000")), QColor(QStringLiteral("#1a1200"))) > 6.0);
    assert(OutlineBadge::contrastRatio(QColor(QStringLiteral("#ffb000")), QColor(QStringLiteral("#000000"))) > 15.0);

    cfg.letterColorAuto = false;
    cfg.letterColor = QColor(QStringLiteral("#ffb000")); // Amber letter

    // 1. Amber background (#ffb000) -> Must fall back to dark text to guarantee contrast!
    QImage amberOnAmberBadge = renderBadgeImage(cfg, QLatin1Char('D'), QColor(QStringLiteral("#ffb000")), QColor(), false, 28, 1.0, QString(), QIcon(), QImage(), QStringLiteral("Space"), true);
    assert(!amberOnAmberBadge.isNull());
    bool foundContrastingDarkText = false;
    for (int y = 5; y < amberOnAmberBadge.height() - 5; ++y) {
        for (int x = 5; x < 25; ++x) {
            const QColor pCol = amberOnAmberBadge.pixelColor(x, y);
            if (pCol.red() < 60 && pCol.green() < 60 && pCol.blue() < 60 && pCol.alpha() > 200) {
                foundContrastingDarkText = true;
                break;
            }
        }
        if (foundContrastingDarkText) break;
    }
    assert(foundContrastingDarkText);

    // 2. Dark CRT background (#1a1200) -> Contrast ratio > 6.0, so amber text (#ffb000) MUST be preserved!
    QImage amberOnDarkBadge = renderBadgeImage(cfg, QLatin1Char('D'), QColor(QStringLiteral("#1a1200")), QColor(), false, 28, 1.0);
    assert(!amberOnDarkBadge.isNull());
    bool foundAmberLetterPixel = false;
    for (int y = 5; y < amberOnDarkBadge.height() - 5; ++y) {
        for (int x = 5; x < 25; ++x) {
            const QColor pCol = amberOnDarkBadge.pixelColor(x, y);
            if (pCol.red() > 200 && pCol.green() > 140 && pCol.blue() < 50 && pCol.alpha() > 200) {
                foundAmberLetterPixel = true;
                break;
            }
        }
        if (foundAmberLetterPixel) break;
    }
    assert(foundAmberLetterPixel);

    // 3. HUD pill with Amber on Amber -> Must also fall back to contrasting dark letter
    QImage hudAmberPill = renderOffscreenTargetPill(cfg, QLatin1Char('D'), QColor(QStringLiteral("#ffb000")), QColor(), QStringLiteral("Pulpit 1"), QStringLiteral("Terminal"), 36, 1.0, QString(), QIcon(), QImage(), true, QStringLiteral("Space"), true);
    assert(!hudAmberPill.isNull());
    bool foundHudDarkText = false;
    for (int y = 5; y < hudAmberPill.height() - 5; ++y) {
        for (int x = 5; x < 35; ++x) {
            const QColor pCol = hudAmberPill.pixelColor(x, y);
            if (pCol.red() < 60 && pCol.green() < 60 && pCol.blue() < 60 && pCol.alpha() > 200) {
                foundHudDarkText = true;
                break;
            }
        }
        if (foundHudDarkText) break;
    }
    assert(foundHudDarkText);
}

void testWindowPreviewOnWindowBadges()
{
    OutlineBadge::BadgeConfig cfg;
    cfg.windowBadgeSize = 28;
    cfg.thumbnailWidth = 56;
    cfg.thumbnailHeight = 32;
    cfg.showThumbnail = false;

    QImage badgeNoThumb = renderBadgeImage(cfg, QLatin1Char('K'), QColor(41, 128, 185), Qt::white, false, 28, 1.0);
    assert(!badgeNoThumb.isNull());
    assert(badgeNoThumb.height() == 28);

    // Create a 64x36 test thumbnail with distinct red/blue halves
    QImage testThumb(64, 36, QImage::Format_RGBA8888);
    testThumb.fill(QColor(0, 120, 215, 255));
    {
        QPainter p(&testThumb);
        p.fillRect(0, 0, 32, 36, QColor(220, 40, 40, 255));
    }

    cfg.showThumbnail = true;
    const qreal computedW = OutlineBadge::computeBadgeWidth(cfg, 28);
    QImage badgeWithThumb = renderBadgeImage(cfg, QLatin1Char('K'), QColor(41, 128, 185), Qt::white, false, 28, 1.0,
                                             QString(), QIcon(), testThumb);
    assert(!badgeWithThumb.isNull());
    assert(badgeWithThumb.height() == 28);
    assert(badgeWithThumb.width() == qRound(computedW));
    assert(badgeWithThumb.width() > badgeNoThumb.width());

    // Verify thumbnail pixels were actually drawn onto the badge
    bool foundThumbPixel = false;
    for (int y = 4; y < badgeWithThumb.height() - 4; ++y) {
        for (int x = 30; x < badgeWithThumb.width() - 4; ++x) {
            const QColor col = badgeWithThumb.pixelColor(x, y);
            // Should find red pixel from the left half of testThumb
            if (col.red() > 180 && col.blue() < 80) {
                foundThumbPixel = true;
                break;
            }
        }
        if (foundThumbPixel) break;
    }
    assert(foundThumbPixel);
}

void testHudMarkColorModes()
{
    OutlineBadge::BadgeConfig cfg;
    cfg.hudBadgeSize = 36;
    const QColor markColor(QStringLiteral("#f1c40f")); // Bright yellow mark

    // Mode 0: Dark card with mark border & badge (Default / Recommended)
    cfg.hudMarkColorMode = 0;
    QImage hudDark = renderOffscreenTargetPill(cfg, QLatin1Char('M'), markColor, Qt::black,
                                             QStringLiteral("Desktop 1"), QStringLiteral("Terminal"), 36, 1.0,
                                             QStringLiteral("Dev"), QIcon(), QImage(), true);
    assert(!hudDark.isNull());
    // Sample background of the card in the gap between badge and text
    const int sampleX = 8 + (hudDark.height() - 8) + 4;
    const int sampleY = hudDark.height() / 2;
    const QColor bgDark = hudDark.pixelColor(sampleX, sampleY);
    // Charcoal base has low RGB values
    assert(bgDark.red() < 40 && bgDark.green() < 40 && bgDark.blue() < 45);
    // Badge background inside letter badge is vibrant undimmed yellow
    const QColor badgeBg = hudDark.pixelColor(12, 10);
    assert(badgeBg.red() > 220 && badgeBg.green() > 180 && badgeBg.blue() < 30);

    // Mode 1: Full mark color
    cfg.hudMarkColorMode = 1;
    QImage hudFull = renderOffscreenTargetPill(cfg, QLatin1Char('M'), markColor, Qt::black,
                                             QStringLiteral("Desktop 1"), QStringLiteral("Terminal"), 36, 1.0,
                                             QStringLiteral("Dev"), QIcon(), QImage(), true);
    assert(!hudFull.isNull());
    const QColor bgFull = hudFull.pixelColor(sampleX, sampleY);
    assert(bgFull.red() > 180 && bgFull.green() > 140 && bgFull.blue() < 60);

    // Mode 2: Tinted mark color
    cfg.hudMarkColorMode = 2;
    QImage hudTinted = renderOffscreenTargetPill(cfg, QLatin1Char('M'), markColor, Qt::black,
                                               QStringLiteral("Desktop 1"), QStringLiteral("Terminal"), 36, 1.0,
                                               QStringLiteral("Dev"), QIcon(), QImage(), true);
    assert(!hudTinted.isNull());
    const QColor bgTinted = hudTinted.pixelColor(sampleX, sampleY);
    // Tinted has intermediate red/green higher than charcoal
    assert(bgTinted.red() > 60 && bgTinted.green() > 50);
}

void testHudPositionsAndThumbnailLayout()
{
    // Create distinct test assets
    QImage magentaIconImg(20, 20, QImage::Format_RGBA8888);
    magentaIconImg.fill(QColor(255, 0, 255)); // Bright Magenta
    QIcon testIcon(QPixmap::fromImage(magentaIconImg));

    QImage cyanThumbImg(80, 45, QImage::Format_RGBA8888);
    cyanThumbImg.fill(QColor(0, 255, 255)); // Bright Cyan

    OutlineBadge::BadgeConfig cfg;
    cfg.showIcon = true;
    cfg.showThumbnail = true;
    cfg.thumbnailWidth = 80;
    cfg.thumbnailHeight = 45;
    cfg.iconSize = 20;

    // 1. Top/Bottom HUD position (0 = Bottom, 1 = Top) -> preview must be UNDER badges
    for (int pos : {0, 1}) {
        cfg.hudPosition = pos;

        // Without thumbnail: compact single-row pill
        cfg.showThumbnail = false;
        QImage pillNoThumb = renderOffscreenTargetPill(cfg, QLatin1Char('A'), QColor(40, 44, 52), Qt::white,
                                                      QStringLiteral("Desktop 1"), QStringLiteral("Editor"), 36, 1.0,
                                                      QString(), testIcon, QImage());
        assert(!pillNoThumb.isNull());
        const int singleRowH = pillNoThumb.height();

        // With thumbnail: window preview is stacked underneath, increasing height by thumbH + gap
        cfg.showThumbnail = true;
        QImage pillWithThumb = renderOffscreenTargetPill(cfg, QLatin1Char('A'), QColor(40, 44, 52), Qt::white,
                                                        QStringLiteral("Desktop 1"), QStringLiteral("Editor"), 36, 1.0,
                                                        QString(), testIcon, cyanThumbImg);
        assert(!pillWithThumb.isNull());
        assert(pillWithThumb.height() > singleRowH + 30);

        // Verify cyan pixels from the thumbnail appear in the lower half (under badges)
        const int midX = pillWithThumb.width() / 2;
        const int lowerY = pillWithThumb.height() - 20;
        const QColor lowerColor = pillWithThumb.pixelColor(midX, lowerY);
        assert(lowerColor.green() > 200 && lowerColor.blue() > 200);
    }

    // 2. Left/Right HUD position (2 = Left, 3 = Right) -> icon between badge and preview: [Badge] [Icon] [Preview] [Text]
    for (int pos : {2, 3}) {
        cfg.hudPosition = pos;
        cfg.hudShowThumbnail = true;
        cfg.hudShowIcon = true;
        cfg.showThumbnail = true;
        cfg.showIcon = true;

        QImage pillSide = renderOffscreenTargetPill(cfg, QLatin1Char('B'), QColor(30, 34, 40), Qt::white,
                                                   QStringLiteral("Desktop 2"), QStringLiteral("Firefox"), 36, 1.0,
                                                   QStringLiteral("Web"), testIcon, cyanThumbImg);
        assert(!pillSide.isNull());

        // In side mode, it's a single row, so height is standard pill height
        assert(pillSide.height() < 60);

        // Icon (magenta) is BETWEEN letter badge and preview (around x = 60..70)
        const int iconSampleX = 66;
        const int sampleY = pillSide.height() / 2;
        const QColor iconColor = pillSide.pixelColor(iconSampleX, sampleY);
        assert(iconColor.red() > 200 && iconColor.blue() > 200 && iconColor.green() < 60);

        // Preview (cyan) is to the right of icon (around x = 110..130)
        const int thumbSampleX = 115;
        const QColor thumbColor = pillSide.pixelColor(thumbSampleX, sampleY);
        assert(thumbColor.green() > 200 && thumbColor.blue() > 200);
    }
}

void testIndependentWindowAndHudBadges()
{
    QImage magentaIconImg(20, 20, QImage::Format_RGBA8888);
    magentaIconImg.fill(QColor(255, 0, 255));
    QIcon testIcon(QPixmap::fromImage(magentaIconImg));

    QImage cyanThumbImg(80, 45, QImage::Format_RGBA8888);
    cyanThumbImg.fill(QColor(0, 255, 255));

    OutlineBadge::BadgeConfig cfg;
    // Window badges: only icon, NO preview
    cfg.windowShowIcon = true;
    cfg.windowShowThumbnail = false;
    cfg.windowIconSize = 18;
    cfg.windowBadgeSize = 28;

    // HUD badges: only preview, NO icon
    cfg.hudShowIcon = false;
    cfg.hudShowThumbnail = true;
    cfg.hudBadgeSize = 40;
    cfg.hudThumbnailWidth = 90;
    cfg.hudThumbnailHeight = 50;

    // 1. Render window badge
    QImage winBadge = renderBadgeImage(cfg, QLatin1Char('W'), QColor(35, 38, 41), Qt::white,
                                       false, 0, 1.0, QString(), testIcon, cyanThumbImg);
    assert(!winBadge.isNull());
    bool hasMagenta = false;
    bool hasCyan = false;
    for (int y = 0; y < winBadge.height(); ++y) {
        for (int x = 0; x < winBadge.width(); ++x) {
            const QColor c = winBadge.pixelColor(x, y);
            if (c.red() > 200 && c.blue() > 200 && c.green() < 60) hasMagenta = true;
            if (c.green() > 200 && c.blue() > 200 && c.red() < 60) hasCyan = true;
        }
    }
    assert(hasMagenta);
    assert(!hasCyan);

    // 2. Render HUD pill
    QImage hudPill = renderOffscreenTargetPill(cfg, QLatin1Char('H'), QColor(35, 38, 41), Qt::white,
                                              QStringLiteral("Desk 1"), QStringLiteral("Test"), 0, 1.0,
                                              QString(), testIcon, cyanThumbImg);
    assert(!hudPill.isNull());
    bool hudHasMagenta = false;
    bool hudHasCyan = false;
    for (int y = 0; y < hudPill.height(); ++y) {
        for (int x = 0; x < hudPill.width(); ++x) {
            const QColor c = hudPill.pixelColor(x, y);
            if (c.red() > 200 && c.blue() > 200 && c.green() < 60) hudHasMagenta = true;
            if (c.green() > 200 && c.blue() > 200 && c.red() < 60) hudHasCyan = true;
        }
    }
    assert(!hudHasMagenta);
    assert(hudHasCyan);
}

void testRecentBadgeAndIncludeAll()
{
    using OutlineBadge::BadgeConfig;
    using OutlineBadge::computeBadgeWidth;
    using OutlineBadge::renderBadgeImage;
    using OutlineBadge::renderOffscreenTargetPill;

    BadgeConfig cfg;
    assert(!cfg.hudIncludeAll);
    assert(!cfg.livePreviews);
    assert(cfg.badgeTimeout == 5);
    assert(cfg.jumpRecentKey == QStringLiteral("Space"));

    // 1. computeBadgeWidth with recentKey
    const qreal standardW = computeBadgeWidth(cfg, 34);
    const qreal recentW = computeBadgeWidth(cfg, 34, QString(), QStringLiteral("Space"));
    assert(recentW > standardW);

    // 2. renderBadgeImage with recentKey
    QImage recentBadge = renderBadgeImage(cfg, QLatin1Char('D'), QColor(52, 152, 219), Qt::white,
                                          true, 34, 1.0, QString(), QIcon(), QImage(),
                                          QStringLiteral("Space"), true);
    assert(!recentBadge.isNull());
    assert(recentBadge.width() == qRound(recentW));
    assert(recentBadge.width() > qRound(standardW));

    // 2b. renderBadgeImage with recentKey + label + thumbnail
    cfg.windowShowThumbnail = true;
    QImage testThumb(56, 32, QImage::Format_ARGB32_Premultiplied);
    testThumb.fill(QColor(255, 0, 0));
    const QString testLabel = QStringLiteral("Editor");
    const qreal recentFullW = computeBadgeWidth(cfg, 34, testLabel, QStringLiteral("Space"));
    QImage fullBadge = renderBadgeImage(cfg, QLatin1Char('D'), QColor(52, 152, 219), Qt::white,
                                        true, 34, 1.0, testLabel, QIcon(), testThumb,
                                        QStringLiteral("Space"), true);
    assert(!fullBadge.isNull());
    assert(fullBadge.width() == qRound(recentFullW));
    assert(fullBadge.width() > recentBadge.width());

    // 3. renderOffscreenTargetPill with recentKey and isRecent
    QImage recentPill = renderOffscreenTargetPill(cfg, QLatin1Char('D'), QColor(52, 152, 219), Qt::white,
                                                  QStringLiteral("Pulpit 1"), QStringLiteral("Dolphin"),
                                                  36, 1.0, QString(), QIcon(), QImage(),
                                                  false, QStringLiteral("Space"), true);
    assert(!recentPill.isNull());
    assert(recentPill.width() > 100);
}

void testHudBadgeOcclusionAvoidance()
{
    using OutlineBadge::BadgeConfig;
    using OutlineBadge::computeBadgeRect;
    using OutlineBadge::computeBadgeWidth;
    using OutlineBadge::computeHudPillPositions;
    using OutlineBadge::computeHudPillSize;
    using OutlineBadge::renderOffscreenTargetPill;

    BadgeConfig cfg;
    cfg.hudPosition = 0; // Bottom
    cfg.hudBadgeSize = 36;

    // 1. Verify computeHudPillSize matches renderOffscreenTargetPill dimensions
    const QString loc = QStringLiteral("Desktop 1");
    const QString cap = QStringLiteral("Firefox Browser");
    const QSizeF pillSize = computeHudPillSize(cfg, loc, cap, 36, 1.0);
    const QImage renderedPill = renderOffscreenTargetPill(cfg, QLatin1Char('F'), QColor(231, 76, 60), Qt::white, loc, cap, 36, 1.0);
    assert(qRound(pillSize.width()) == renderedPill.width());
    assert(qRound(pillSize.height()) == renderedPill.height());

    // 2. HUD Pill positioning on a 1920x1080 screen
    const QRectF screenRect(0, 0, 1920, 1080);
    QList<QSizeF> hudPills = { pillSize, pillSize };
    QList<QRectF> hudRects = computeHudPillPositions(hudPills, screenRect, 0);
    assert(hudRects.size() == 2);
    // Both HUD pills are at the bottom of the screen
    for (const QRectF &hr : hudRects) {
        assert(hr.bottom() <= screenRect.bottom());
        assert(hr.top() >= 950.0); // comfortably near the bottom
    }

    // 3. A window positioned at the bottom of the screen overlapping HUD pills
    const QRectF windowGeo(400, 700, 1120, 380);
    const int badgeH = 34;
    const qreal badgeW = computeBadgeWidth(cfg, badgeH);

    // Initial position: Bottom (pos 7)
    QRectF bottomBadgeRect = computeBadgeRect(windowGeo, 7, badgeW, badgeH, 0);
    // bottomBadgeRect should overlap with at least one HUD pill at the bottom
    bool bottomOverlapsHud = false;
    for (const QRectF &hr : hudRects) {
        if (hr.intersects(bottomBadgeRect)) {
            bottomOverlapsHud = true;
            break;
        }
    }
    assert(bottomOverlapsHud);

    // Occlusion check & alternative position search:
    const int altPositions[] = { 4 /* Center */, 1 /* Top */, 0 /* TopLeft */, 2 /* TopRight */, 7 /* Bottom */, 6 /* BottomLeft */, 8 /* BottomRight */, 3 /* Left */, 5 /* Right */ };
    bool foundVisiblePosition = false;
    QRectF finalBadgeRect = bottomBadgeRect;

    for (int altPos : altPositions) {
        if (altPos == 7) continue; // skip initial position
        QRectF altRect = computeBadgeRect(windowGeo, altPos, badgeW, badgeH, 0);
        bool occludedByHud = false;
        for (const QRectF &hr : hudRects) {
            if (hr.intersects(altRect)) {
                occludedByHud = true;
                break;
            }
        }
        if (!occludedByHud) {
            finalBadgeRect = altRect;
            foundVisiblePosition = true;
            break;
        }
    }

    // Assert that an alternative unoccluded position was found (Center: pos 4)
    assert(foundVisiblePosition);
    assert(finalBadgeRect != bottomBadgeRect);
    // Verify final badge position does NOT intersect any HUD card
    for (const QRectF &hr : hudRects) {
        assert(!hr.intersects(finalBadgeRect));
    }
}

void testBackgroundWindowBadgeOcclusionAvoidance()
{
    using OutlineBadge::BadgeConfig;
    using OutlineBadge::computeBadgeWidth;
    using OutlineBadge::isBadgeRectOccluded;
    using OutlineBadge::findBestBadgePosition;

    const QRectF screenRect(0, 0, 1920, 1080);
    const QRectF backgroundWindowGeo(0, 0, 1920, 1080);
    const QRectF activeForegroundWindowGeo(560, 240, 800, 600); // Centered window on top

    BadgeConfig cfg;
    const int badgeH = 34;
    const qreal badgeW = computeBadgeWidth(cfg, badgeH);

    // Case 1: HUD is at bottom (Header, Hint Bar, and Pills all at bottom)
    const QRectF hudHeaderBottom(460, 940, 1000, 44);
    const QRectF hudHintBarBottom(460, 992, 1000, 36);
    const QRectF hudPill1Bottom(700, 1036, 250, 36);
    const QRectF hudPill2Bottom(970, 1036, 250, 36);
    const QList<QRectF> hudCollisionBottom = { hudHeaderBottom, hudHintBarBottom, hudPill1Bottom, hudPill2Bottom };
    const QList<QRectF> occludingWindows = { activeForegroundWindowGeo };

    // Initial position of background window: Center (4)
    bool foundVisible = false;
    QRectF bestPosBottom = findBestBadgePosition(
        backgroundWindowGeo, 4 /* Center */, badgeW, badgeH, 12.0, screenRect,
        occludingWindows, hudCollisionBottom, &foundVisible);

    assert(foundVisible);
    // Center is occluded by foreground window:
    assert(!activeForegroundWindowGeo.intersects(bestPosBottom));
    // Must NOT be occluded by any HUD element at the bottom:
    for (const QRectF &hudElem : hudCollisionBottom) {
        assert(!hudElem.intersects(bestPosBottom));
    }
    // With Center and Bottom occluded, it should choose Top (1), TopLeft (0), or TopRight (2)
    assert(bestPosBottom.top() < 100.0);

    // Case 2: HUD is at Top (Header, Pills, Hint bar at top)
    const QRectF hudHeaderTop(460, 12, 1000, 44);
    const QRectF hudPill1Top(700, 64, 250, 36);
    const QRectF hudPill2Top(970, 64, 250, 36);
    const QRectF hudHintBarTop(460, 108, 1000, 36);
    const QList<QRectF> hudCollisionTop = { hudHeaderTop, hudPill1Top, hudPill2Top, hudHintBarTop };

    foundVisible = false;
    QRectF bestPosTop = findBestBadgePosition(
        backgroundWindowGeo, 4 /* Center */, badgeW, badgeH, 12.0, screenRect,
        occludingWindows, hudCollisionTop, &foundVisible);

    assert(foundVisible);
    assert(!activeForegroundWindowGeo.intersects(bestPosTop));
    for (const QRectF &hudElem : hudCollisionTop) {
        assert(!hudElem.intersects(bestPosTop));
    }

    // Full-width Top HUD (covers entire top margin: Top, TopLeft, TopRight):
    const QRectF fullWidthTopHeader(0, 0, 1920, 160);
    foundVisible = false;
    QRectF bestPosFullTop = findBestBadgePosition(
        backgroundWindowGeo, 4 /* Center */, badgeW, badgeH, 12.0, screenRect,
        occludingWindows, { fullWidthTopHeader }, &foundVisible);

    assert(foundVisible);
    assert(!activeForegroundWindowGeo.intersects(bestPosFullTop));
    assert(!fullWidthTopHeader.intersects(bestPosFullTop));
    assert(bestPosFullTop.top() >= 160.0);

    // Case 4: Default position 7 (Bottom) without occlusion stays at bottom
    foundVisible = false;
    QRectF bottomBadge = findBestBadgePosition(
        backgroundWindowGeo, 7 /* Bottom */, badgeW, badgeH, 12.0, screenRect,
        {}, {}, &foundVisible);
    assert(foundVisible);
    assert(bottomBadge.bottom() > 1000.0); // Placed near bottom of screen
    assert(bottomBadge.top() > 900.0);    // NOT pushed to center (540)!

    // When Bottom (7) is specifically occluded by a small obstacle at bottom-center:
    const QRectF bottomCenterObstacle(800, 1000, 320, 80);
    foundVisible = false;
    QRectF bottomFallbackBadge = findBestBadgePosition(
        backgroundWindowGeo, 7 /* Bottom */, badgeW, badgeH, 12.0, screenRect,
        { bottomCenterObstacle }, {}, &foundVisible);
    assert(foundVisible);
    // Should fallback to BottomLeft (6) or BottomRight (8), staying at bottom!
    assert(bottomFallbackBadge.bottom() > 1000.0);
    assert(!bottomCenterObstacle.intersects(bottomFallbackBadge));

    // Case 5: Complete occlusion of entire window
    QList<QRectF> fullObstacles = {
        QRectF(0, 0, 960, 540),       // Top-Left quadrant
        QRectF(960, 0, 960, 540),     // Top-Right quadrant
        QRectF(0, 540, 960, 540),     // Bottom-Left quadrant
        QRectF(960, 540, 960, 540)    // Bottom-Right quadrant
    };
    foundVisible = false;
    findBestBadgePosition(
        backgroundWindowGeo, 4 /* Center */, badgeW, badgeH, 12.0, screenRect,
        fullObstacles, {}, &foundVisible);
    assert(!foundVisible);

    // Case 6: Aggressive unoccluded visible region search
    // Block all 9 standard discrete anchor zones, but leave an unoccluded visible patch:
    // e.g. obstacle covers top border, bottom border, right border, center, and left margin,
    // leaving a clear patch at (200, 300, 200, 150)
    QList<QRectF> partialObstacles = {
        QRectF(0, 0, 1920, 200),        // Blocks TopLeft, Top, TopRight
        QRectF(0, 880, 1920, 200),      // Blocks BottomLeft, Bottom, BottomRight
        QRectF(0, 200, 150, 680),       // Blocks Left
        QRectF(1400, 200, 520, 680),    // Blocks Right
        QRectF(500, 200, 900, 680)      // Blocks Center and central areas
    };
    // Remaining unoccluded patch is in range x: [150, 500], y: [200, 880] (size: 350x680)
    foundVisible = false;
    QRectF aggressiveBadge = findBestBadgePosition(
        backgroundWindowGeo, 4 /* Center */, badgeW, badgeH, 12.0, screenRect,
        partialObstacles, {}, &foundVisible);
    assert(foundVisible);
    // Must be completely inside the unoccluded patch and not occluded by any obstacle
    assert(aggressiveBadge.left() >= 150.0);
    assert(aggressiveBadge.right() <= 500.0);
    assert(aggressiveBadge.top() >= 200.0);
    assert(aggressiveBadge.bottom() <= 880.0);
    for (const QRectF &obs : partialObstacles) {
        assert(!obs.intersects(aggressiveBadge));
    }
}

void testWindowBadgesEnabledConfig()
{
    OutlineBadge::BadgeConfig cfgDefault;
    assert(cfgDefault.windowBadgesEnabled == true);

    OutlineBadge::BadgeConfig cfgHudOnly;
    cfgHudOnly.windowBadgesEnabled = false;
    cfgHudOnly.hudIncludeAll = true;
    assert(cfgHudOnly.windowBadgesEnabled == false);
    assert(cfgHudOnly.hudIncludeAll == true);

    // Continuous background badge filtering logic (BadgeDisplayMode == 1)
    // Active window must be excluded from continuous background badges
    void *dummyActiveWindow = reinterpret_cast<void *>(0x1234);
    void *dummyBackgroundWindow1 = reinterpret_cast<void *>(0x5678);
    void *dummyBackgroundWindow2 = reinterpret_cast<void *>(0x9abc);

    QList<void *> candidates = { dummyActiveWindow, dummyBackgroundWindow1, dummyBackgroundWindow2 };
    QList<void *> renderedContinuousBadges;
    for (void *target : candidates) {
        if (target == dummyActiveWindow) {
            continue; // Must not be rendered on active window
        }
        renderedContinuousBadges.append(target);
    }
    assert(renderedContinuousBadges.size() == 2);
    assert(!renderedContinuousBadges.contains(dummyActiveWindow));
    assert(renderedContinuousBadges.contains(dummyBackgroundWindow1));
    assert(renderedContinuousBadges.contains(dummyBackgroundWindow2));
}

void testHudWindowGroupingAndFrames()
{
    OutlineBadge::BadgeConfig cfg;
    assert(cfg.hudGroupWindows == true);

    // Pill size with group count
    const QSizeF singleSize = OutlineBadge::computeHudPillSize(cfg, QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 36, 1.0, QString(), false, false, QSize(), QString(), false, 0);
    const QSizeF groupSize = OutlineBadge::computeHudPillSize(cfg, QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 36, 1.0, QString(), false, false, QSize(), QString(), false, 3);
    assert(groupSize.width() >= singleSize.width());
    Q_UNUSED(singleSize);
    Q_UNUSED(groupSize);

    // Render offscreen pill with group count
    const QImage pillImg = OutlineBadge::renderOffscreenTargetPill(cfg, QChar('F'), QColor(52, 152, 219), Qt::white,
                                                                   QStringLiteral("Desktop 1"), QStringLiteral("Firefox"), 36, 1.0,
                                                                   QString(), QIcon(), QImage(), true, QString(), false, 3);
    assert(!pillImg.isNull());
    assert(pillImg.width() > 0 && pillImg.height() > 0);

    // Group container frame
    const QSizeF frameSize(320.0, 90.0);
    const QImage frameImg = OutlineBadge::renderGroupContainerFrame(frameSize, QChar('F'), QColor(52, 152, 219),
                                                                    QStringLiteral("Firefox"), 3, 1.0);
    assert(!frameImg.isNull());
    assert(frameImg.width() == 320);
    assert(frameImg.height() == 90);

    // High DPI scale 2.0
    const QImage frameImgHiDpi = OutlineBadge::renderGroupContainerFrame(frameSize, QChar('F'), QColor(52, 152, 219),
                                                                         QStringLiteral("Firefox"), 3, 2.0);
    assert(!frameImgHiDpi.isNull());
    assert(frameImgHiDpi.width() == 640);
    assert(frameImgHiDpi.height() == 180);
}

void testHudActionHintBar()
{
    // 1. Main Jump Mode Hint Bar
    QImage barDef = OutlineBadge::renderHudActionHintBar(1.0, false, 0);
    assert(!barDef.isNull());
    assert(barDef.width() > 100);
    assert(barDef.height() >= 20);

    // 2. Sub-Leap Hint Bar
    QImage barSub = OutlineBadge::renderHudActionHintBar(1.0, true, 0);
    assert(!barSub.isNull());
    assert(barSub.width() > 100);

    // 3. Hint Bar with active views
    for (int v = 0; v <= 3; ++v) {
        QImage barEn = OutlineBadge::renderHudActionHintBar(1.25, false, v);
        assert(!barEn.isNull());
        assert(barEn.width() > 100);
    }

    // 4. Custom Workspace View
    QImage barWs = OutlineBadge::renderHudActionHintBar(1.0, false, 1, QStringLiteral("View: 📁 Backend"), QColor(52, 152, 219));
    assert(!barWs.isNull());
    assert(barWs.width() > 100);

    // 5. Super Jump Mode Hint Bar
    QImage barSuper = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, true);
    assert(!barSuper.isNull());
    assert(barSuper.width() > 100);

    // 6. Constrained max width wrapping
    QImage barWrapped = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, false, false, 500.0);
    assert(!barWrapped.isNull());
    assert(barWrapped.width() <= 520);
    assert(barWrapped.height() > barDef.height());

    // 7. Custom hints font size & dynamic scaling
    QImage barCustomFont = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, false, false, 0.0, 16);
    assert(!barCustomFont.isNull());
    assert(barCustomFont.height() > barDef.height());

    // 8. Large hints font sizes (24pt and 32pt)
    QImage barLarge24 = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, false, false, 0.0, 24);
    assert(!barLarge24.isNull());
    assert(barLarge24.height() >= 48);
    // Pill capsule corner pixel (0, 0) must be transparent
    assert(qAlpha(barLarge24.pixel(0, 0)) == 0);

    QImage barLarge32 = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, false, false, 0.0, 32);
    assert(!barLarge32.isNull());
    assert(barLarge32.height() > barLarge24.height());
    assert(qAlpha(barLarge32.pixel(0, 0)) == 0);

    // 9. Single candidate / Enter to select Hint Bar
    QImage barSingleAudio = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, true, false, 0.0, 0, LeapKTheme::Theme(), false, false, false, 1);
    assert(!barSingleAudio.isNull());
    assert(barSingleAudio.width() > 100);

    QImage barSingleJump = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, false, false, 0.0, 0, LeapKTheme::Theme(), false, false, false, 1);
    assert(!barSingleJump.isNull());
    assert(barSingleJump.width() > 100);

    QImage barMultiAudio = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, true, false, 0.0, 0, LeapKTheme::Theme(), false, false, false, 3);
    assert(!barMultiAudio.isNull());
    assert(barMultiAudio.width() > 100);
}

void testHudModeHeader()
{
    // 1. View Navigation Tabs (with separated Stash drawer)
    QList<OutlineBadge::HudModeHeaderView> views;
    views.append({QStringLiteral("💻 Standard"), QColor(230, 126, 34), 4, true});
    views.append({QStringLiteral("📁 Backend"), QColor(52, 152, 219), 2, false});
    views.append({QStringLiteral("🌐 All"), QColor(155, 89, 182), 6, false});

    QList<QRectF> tabRects1;
    QImage header1 = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views, 3, false, QString(), false, false, 0, false, QString(), 1, 0, 44, 0, LeapKTheme::Theme(), nullptr, false, 0, &tabRects1);
    assert(!header1.isNull());
    assert(header1.width() > 200);
    assert(header1.height() >= 30);
    assert(tabRects1.size() == 3);
    assert(tabRects1[0].width() > 10);
    assert(tabRects1[1].width() > 10);
    assert(tabRects1[2].width() > 10);
    assert(tabRects1[0].right() <= tabRects1[1].left());
    assert(tabRects1[1].right() <= tabRects1[2].left());

    // Verify inactive workspace tabs are colored with their configured workspace color:
    // Tab 1 is Backend (Blue QColor(52, 152, 219)): background tint should have strong blue channel
    const QColor backendBg = header1.pixelColor(qRound(tabRects1[1].left() + 6), qRound(tabRects1[1].center().y()));
    assert(backendBg.blue() > backendBg.red());

    // Tab 2 is All (Purple QColor(155, 89, 182)): background tint should have strong red and blue channels
    const QColor allBg = header1.pixelColor(qRound(tabRects1[2].left() + 6), qRound(tabRects1[2].center().y()));
    assert(allBg.red() > allBg.green() && allBg.blue() > allBg.green());

    QImage header2 = OutlineBadge::renderHudModeHeader(1.5, false, QString(), QColor(), 0, views, 1, false);
    assert(!header2.isNull());
    assert(header2.width() > 300);

    // 2. Stash Mode Header Banner
    QImage stash1 = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, {}, 2, true, QStringLiteral("📁 Backend"));
    assert(!stash1.isNull());
    assert(stash1.width() > 200);
    assert(stash1.height() >= 30);

    QImage stash2 = OutlineBadge::renderHudModeHeader(1.25, false, QString(), QColor(), 0, {}, 2, true, QStringLiteral("💻 Standard"));
    assert(!stash2.isNull());
    assert(stash2.width() > 200);

    // 3. Sub-Leap Mode Header Banner
    QImage subLeap1 = OutlineBadge::renderHudModeHeader(1.0, true, QStringLiteral("Firefox"), QColor(230, 126, 34), 3, {});
    assert(!subLeap1.isNull());
    assert(subLeap1.width() > 200);
    assert(subLeap1.height() >= 30);

    QImage subLeap2 = OutlineBadge::renderHudModeHeader(1.25, true, QStringLiteral("Alacritty"), QColor(52, 152, 219), 2, {});
    assert(!subLeap2.isNull());
    assert(subLeap2.width() > 200);

    // 4. Super Jump Mode Header Banner
    QImage superJump = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, {}, -1, false, QStringLiteral("📁 Dev"), true);
    assert(!superJump.isNull());
    assert(superJump.width() > 200);
    assert(superJump.height() >= 30);

    // 5. Custom nav font size
    QImage headerCustomNav = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views, 3, false, QString(), false, false, 0, false, QString(), 1, 0, 44, 18);
    assert(!headerCustomNav.isNull());
    assert(headerCustomNav.height() > header1.height());

    // 6. Themed Navigation Icons & Shapes
    const auto themes = LeapKTheme::builtInThemes();
    const auto cyberTheme = themes[1]; // Cyberpunk
    const auto matrixTheme = themes[2]; // Matrix Retro
    const auto nordicTheme = themes[3]; // Nordic Frost

    QImage cyberHeader = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views, 2, false, QString(), false, false, 0, false, QString(), 1, 0, 44, 13, cyberTheme);
    assert(!cyberHeader.isNull());
    assert(cyberHeader.width() > 200);

    QImage matrixHeader = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views, 2, false, QString(), false, false, 0, false, QString(), 1, 0, 44, 13, matrixTheme);
    assert(!matrixHeader.isNull());

    QImage nordicHeader = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views, 2, false, QString(), false, false, 0, false, QString(), 1, 0, 44, 13, nordicTheme);
    assert(!nordicHeader.isNull());

    // 7. Graphic SVG icon detection and tab rendering
    const QString sampleSvg = QStringLiteral("<svg width=\"24\" height=\"24\" viewBox=\"0 0 24 24\"><circle cx=\"12\" cy=\"12\" r=\"10\" fill=\"#00ffff\"/></svg>");
    assert(OutlineBadge::isNavGraphicIcon(sampleSvg));
    assert(OutlineBadge::isNavGraphicIcon(QStringLiteral("theme:folder")));
    assert(OutlineBadge::isNavGraphicIcon(QStringLiteral("system:preferences-system-windows")));
    assert(OutlineBadge::isNavGraphicIcon(QStringLiteral("/usr/share/icons/test.svg")));
    assert(!OutlineBadge::isNavGraphicIcon(QStringLiteral("⚡")));
    assert(!OutlineBadge::isNavGraphicIcon(QStringLiteral("[SYS]")));

    QList<OutlineBadge::HudModeHeaderView> svgViews;
    svgViews.append({QStringLiteral("Standard"), QColor(230, 126, 34), 3, true, false, sampleSvg});
    svgViews.append({QStringLiteral("Code"), QColor(52, 152, 219), 5, false, false, QStringLiteral("theme:folder")});

    QImage svgHeader = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, svgViews, 1, false);
    assert(!svgHeader.isNull());
    assert(svgHeader.width() > 150);

    // 8. Close button rect output verification
    QRectF closeRect;
    QImage headerWithClose = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views, 3, false, QString(), false, false, 0, false, QString(), 1, 0, 44, 0, LeapKTheme::Theme(), &closeRect);
    assert(!headerWithClose.isNull());
    assert(closeRect.isValid());
    assert(closeRect.width() > 20);
    assert(closeRect.height() > 15);
    assert(closeRect.right() <= headerWithClose.width());

    QRectF superJumpCloseRect;
    QImage sjWithClose = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, {}, -1, false, QStringLiteral("📁 Dev"), true, false, 0, false, QString(), 1, 0, 44, 0, LeapKTheme::Theme(), &superJumpCloseRect);
    assert(!sjWithClose.isNull());
    assert(superJumpCloseRect.isValid());
    assert(superJumpCloseRect.width() > 20);
    assert(superJumpCloseRect.height() > 15);
}

void testStashBadgeStyling()
{
    OutlineBadge::BadgeConfig cfg;
    cfg.hudBadgeSize = 32;

    const QColor vibrantOrange(230, 126, 34);

    // 1. Normal vs Stashed offscreen HUD pill
    const QImage pillNormal = OutlineBadge::renderOffscreenTargetPill(cfg, QChar('S'), vibrantOrange, Qt::white,
                                                                      QStringLiteral("Desktop 1"), QStringLiteral("Konsole"),
                                                                      32, 1.0, QString(), QIcon(), QImage(), true, QString(), false, 0, false);
    assert(!pillNormal.isNull());

    const QImage pillStashed = OutlineBadge::renderOffscreenTargetPill(cfg, QChar('S'), vibrantOrange, Qt::white,
                                                                       QStringLiteral("📦 Stash"), QStringLiteral("Konsole"),
                                                                       32, 1.0, QString(), QIcon(), QImage(), true, QString(), false, 0, true);
    assert(!pillStashed.isNull());

    // 2. Unmarked stashed pill with prominent emerald dashed frame
    const QImage pillUnmarkedStashed = OutlineBadge::renderOffscreenTargetPill(cfg, QChar('Z'), QColor(), QColor(),
                                                                               QStringLiteral("📦 Stash"), QStringLiteral("Dolphin"),
                                                                               32, 1.0, QString(), QIcon(), QImage(), false, QString(), false, 0, true);
    assert(!pillUnmarkedStashed.isNull());

    // 3. Normal vs Stashed window badge
    const QImage badgeNormal = OutlineBadge::renderBadgeImage(cfg, QChar('K'), vibrantOrange, Qt::white, false, 28, 1.0,
                                                              QString(), QIcon(), QImage(), QString(), false, false);
    assert(!badgeNormal.isNull());

    const QImage badgeStashed = OutlineBadge::renderBadgeImage(cfg, QChar('K'), vibrantOrange, Qt::white, false, 28, 1.0,
                                                               QString(), QIcon(), QImage(), QString(), false, true);
    assert(!badgeStashed.isNull());
    assert(badgeNormal.size() == badgeStashed.size());

    // 4. Stashed window badge with package icon
    const QImage badgeStashedWithIcon = OutlineBadge::renderBadgeImage(cfg, QChar('K'), vibrantOrange, Qt::white, false, 28, 1.0,
                                                                       QStringLiteral("📦"), QIcon(), QImage(), QString(), false, true);
    assert(!badgeStashedWithIcon.isNull());
    assert(badgeStashedWithIcon.width() > badgeNormal.width());

    // 5. Stashed window badge unmarked
    const QImage badgeUnmarkedStashed = OutlineBadge::renderBadgeImage(cfg, QChar('K'), QColor(), QColor(), true, 28, 1.0,
                                                                       QStringLiteral("📦"), QIcon(), QImage(), QString(), false, true);
    assert(!badgeUnmarkedStashed.isNull());
}

void testPinDotBadgeAspectAndContrast()
{
    using OutlineBadge::BadgeConfig;
    using OutlineBadge::computeBadgeWidth;
    using OutlineBadge::renderBadgeImage;
    using OutlineBadge::renderPinDotBadgeImage;

    BadgeConfig cfg;

    // 1. Standalone pin indicator (outside jump mode: hasLetter = false)
    const qreal standaloneW = computeBadgeWidth(cfg, 28, QStringLiteral("●"), QString(), false);
    assert(standaloneW == 28.0);

    const QImage standaloneBadge = renderBadgeImage(cfg, QChar(), QColor(241, 196, 15), Qt::white, false, 28, 1.0, QStringLiteral("●"));
    assert(!standaloneBadge.isNull());
    assert(standaloneBadge.width() == 28);
    assert(standaloneBadge.height() == 28);
    assert(standaloneBadge.width() == standaloneBadge.height()); // Exact 1:1 square, no stretching!

    // 2. Jump mode badge for pinned window (hasLetter = true, letter = 'A', customLabel = "●")
    const qreal jumpW = computeBadgeWidth(cfg, 28, QStringLiteral("●"), QString(), true);
    assert(jumpW > 28.0); // Has both letter and dot

    const QImage jumpBadge = renderBadgeImage(cfg, QLatin1Char('A'), QColor(241, 196, 15), Qt::white, true, 28, 1.0, QStringLiteral("●"));
    assert(!jumpBadge.isNull());
    assert(jumpBadge.width() == qRound(jumpW));
    assert(jumpBadge.height() == 28);

    // 3. Pin dot badge image directly
    const QImage pinDot = renderPinDotBadgeImage(32, 1.0);
    assert(!pinDot.isNull());
    assert(pinDot.width() == 32);
    assert(pinDot.height() == 32);
    assert(pinDot.width() == pinDot.height());

    // 4. Sleek 16px top-bar pinned badge positioning
    const QRectF frameGeo(100, 100, 800, 600);
    const QRectF clientGeo(100, 132, 800, 568); // 32px titlebar
    const QRectF topBarBadge = OutlineBadge::computeTopBarPinnedBadgeRect(frameGeo, clientGeo, true, 16, 16, 0);
    assert(topBarBadge.width() == 16);
    assert(topBarBadge.height() == 16);
    // Vertically centered inside 32px titlebar: top + (32 - 16)/2 = 108
    assert(topBarBadge.top() == 108);
    // Positioned before window buttons on the right: right - 115 - 16 = 900 - 131 = 769
    assert(topBarBadge.left() == 769);
    assert(topBarBadge.bottom() <= clientGeo.top()); // Strictly in titlebar, never in client contents!
}

static void testCursorWarpCalculation()
{
    const QRectF frameGeo(100, 100, 800, 600);
    const QRectF clientGeo(100, 132, 800, 568); // 32px titlebar

    // Mode 0: Disabled
    assert(OutlineBadge::computeCursorWarpPos(0, frameGeo, clientGeo, true).isNull());

    // Mode 1: Center of Window (decorated) -> center of clientGeometry
    const QPointF centerDec = OutlineBadge::computeCursorWarpPos(1, frameGeo, clientGeo, true);
    assert(centerDec == clientGeo.center());
    assert(centerDec.x() == 500.0);
    assert(centerDec.y() == 416.0);

    // Mode 1: Center of Window (undecorated) -> center of frameGeometry
    const QPointF centerUndec = OutlineBadge::computeCursorWarpPos(1, frameGeo, clientGeo, false);
    assert(centerUndec == frameGeo.center());
    assert(centerUndec.x() == 500.0);
    assert(centerUndec.y() == 400.0);

    // Mode 2: Top-Left Titlebar (decorated) -> x: left + 30, y: vertical center of titlebar (100 + 16 = 116)
    const QPointF tlDec = OutlineBadge::computeCursorWarpPos(2, frameGeo, clientGeo, true);
    assert(tlDec.x() == 130.0);
    assert(tlDec.y() == 116.0);
    assert(tlDec.y() < clientGeo.top()); // In titlebar

    // Mode 2: Top-Left (undecorated) -> x: left + 25, y: top + 25
    const QPointF tlUndec = OutlineBadge::computeCursorWarpPos(2, frameGeo, clientGeo, false);
    assert(tlUndec.x() == 125.0);
    assert(tlUndec.y() == 125.0);

    // Empty geometry protection
    assert(OutlineBadge::computeCursorWarpPos(1, QRectF(), QRectF(), false).isNull());
    assert(OutlineBadge::computeCursorWarpPos(2, QRectF(), QRectF(), false).isNull());
}

static void testAudioIndicatorRendering()
{
    // 1. computeBadgeWidth with audio expands width
    const qreal baseW = OutlineBadge::computeBadgeWidth(28.0, QString(), false, false, 1.6, 0, 0, 0, QString(), 0, QString(), 0, QString(), true, false);
    const qreal audioW = OutlineBadge::computeBadgeWidth(28.0, QString(), false, false, 1.6, 0, 0, 0, QString(), 0, QString(), 0, QString(), true, true);
    assert(audioW > baseW);

    // 2. renderBadgeImage with isPlayingAudio
    const QImage badgeImg = OutlineBadge::renderBadgeImage('A', QColor(40, 44, 52), QColor(255, 255, 255), true, 28, 1.0, QString(), false, QIcon(), false, QImage(), false, true);
    assert(!badgeImg.isNull());
    assert(badgeImg.width() >= qRound(audioW));

    // 3. computeHudPillSize with audio expands width
    const QSizeF pillNormal = OutlineBadge::computeHudPillSize(QStringLiteral("Desk 1"), QStringLiteral("Firefox"), 28, 1.0, QString(), false, false, QSize(), QString(), false, 0, false, false, false);
    const QSizeF pillAudio = OutlineBadge::computeHudPillSize(QStringLiteral("Desk 1"), QStringLiteral("Firefox"), 28, 1.0, QString(), false, false, QSize(), QString(), false, 0, false, false, true);
    assert(pillAudio.width() > pillNormal.width());

    // 4. renderOffscreenTargetPill with isPlayingAudio
    const QImage pillImg = OutlineBadge::renderOffscreenTargetPill('F', QColor(40, 44, 52), QColor(255, 255, 255), QStringLiteral("Desk 1"), QStringLiteral("Firefox - YouTube"), 28, 1.0, QString(), false, QIcon(), false, QImage(), false, QString(), false, 0, false, false, true);
    assert(!pillImg.isNull());

    // 5. renderHudModeHeader with workspace tab playing audio
    QList<OutlineBadge::HudModeHeaderView> views;
    views.append({QStringLiteral("Main"), QColor(52, 152, 219), 3, true, false});
    views.append({QStringLiteral("Music"), QColor(46, 204, 113), 2, false, true}); // Audio playing!
    const QImage headerImg = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views);
    assert(!headerImg.isNull());

    // 6. renderHudModeHeader in Audio Filter Mode
    const QImage audioModeImg = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, views, -1, false, QString(), false, true, 2);
    assert(!audioModeImg.isNull());

    // 7. dynamicAudioSpeakerColor contrast adaptation
    const QColor darkBg(35, 38, 41);
    const QColor darkResult = OutlineBadge::dynamicAudioSpeakerColor(darkBg);
    assert(darkResult == QColor(241, 196, 15)); // default yellow on dark background preserves good contrast

    const QColor whiteBg(255, 255, 255);
    const QColor whiteResult = OutlineBadge::dynamicAudioSpeakerColor(whiteBg);
    assert(whiteResult != QColor(241, 196, 15)); // yellow contrast on white is poor (< 1.5)
    assert(OutlineBadge::contrastRatio(whiteResult, whiteBg) >= 4.5); // adapts to high-contrast dark color

    const QColor yellowBg(241, 196, 15);
    const QColor yellowResult = OutlineBadge::dynamicAudioSpeakerColor(yellowBg);
    assert(yellowResult != yellowBg);
    assert(OutlineBadge::contrastRatio(yellowResult, yellowBg) >= 4.5);

    // 8. drawAudioIndicator styles rendering
    QImage testCanvas(64, 64, QImage::Format_ARGB32_Premultiplied);
    testCanvas.fill(Qt::transparent);
    QPainter p(&testCanvas);
    OutlineBadge::drawAudioIndicator(p, QRectF(4, 4, 24, 24), QStringLiteral("speaker_icon"), QColor(241, 196, 15));
    OutlineBadge::drawAudioIndicator(p, QRectF(32, 4, 24, 24), QStringLiteral("soundwave_pulse"), QColor(255, 0, 127));
    OutlineBadge::drawAudioIndicator(p, QRectF(4, 32, 24, 24), QStringLiteral("minimal_dot"), QColor(0, 240, 255));
    p.end();
    assert(!testCanvas.isNull());

    // 9. Audio scaling in computeBadgeWidth and computeHudPillSize
    OutlineBadge::BadgeConfig cfgBase;
    cfgBase.activeTheme.windowBadge.audioIndicatorScale = 1.0;
    cfgBase.activeTheme.hudCard.audioIndicatorScale = 1.0;
    const qreal wBase = OutlineBadge::computeBadgeWidth(cfgBase, 28.0, QString(), QString(), true, true);

    OutlineBadge::BadgeConfig cfgScaled;
    cfgScaled.activeTheme.windowBadge.audioIndicatorScale = 1.5;
    cfgScaled.activeTheme.hudCard.audioIndicatorScale = 1.5;
    const qreal wScaled = OutlineBadge::computeBadgeWidth(cfgScaled, 28.0, QString(), QString(), true, true);
    assert(wScaled > wBase);

    const QSizeF pillBase = OutlineBadge::computeHudPillSize(cfgBase, QStringLiteral("Desk 1"), QStringLiteral("Firefox"), 28, 1.0, QString(), false, false, QSize(), QString(), false, 0, false, false, true);
    const QSizeF pillScaled = OutlineBadge::computeHudPillSize(cfgScaled, QStringLiteral("Desk 1"), QStringLiteral("Firefox"), 28, 1.0, QString(), false, false, QSize(), QString(), false, 0, false, false, true);
    assert(pillScaled.width() > pillBase.width());
}

void testSearchModeRendering()
{
    // 1. Search Mode Header: empty query
    const QImage searchEmpty = OutlineBadge::renderHudModeHeader(1.0, false, QString(), QColor(), 0, {}, -1, false, QString(), false, false, 0, true, QString(), 1, 5);
    assert(!searchEmpty.isNull());
    assert(searchEmpty.width() > 300);
    assert(searchEmpty.height() >= 34);

    // 2. Search Mode Header: active query "code", scope 2 (All + Stash), 3 matches
    const QImage searchQuery = OutlineBadge::renderHudModeHeader(1.25, false, QString(), QColor(), 0, {}, -1, false, QString(), false, false, 0, true, QStringLiteral("code"), 2, 3);
    assert(!searchQuery.isNull());
    assert(searchQuery.width() > searchEmpty.width());

    // 3. Search Mode Card Pill with isSelected = true
    const QImage normalPill = OutlineBadge::renderOffscreenTargetPill('A', QColor(40, 44, 52), QColor(255, 255, 255), QStringLiteral("Desk 1"), QStringLiteral("VS Code"), 28, 1.0, QString(), false, QIcon(), false, QImage(), false, QString(), false, 0, false, false, false, false);
    const QImage selectedPill = OutlineBadge::renderOffscreenTargetPill('A', QColor(40, 44, 52), QColor(255, 255, 255), QStringLiteral("Desk 1"), QStringLiteral("VS Code"), 28, 1.0, QString(), false, QIcon(), false, QImage(), false, QString(), false, 0, false, false, false, true);
    assert(!normalPill.isNull());
    assert(!selectedPill.isNull());
    assert(normalPill.size() == selectedPill.size());

    // 4. Action Hint Bar in Search Mode
    const QImage searchHint = OutlineBadge::renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, false, true);
    assert(!searchHint.isNull());
    assert(searchHint.width() > 200);
}

void testPillThumbnailClippingAndThemes()
{
    // 1. Test Pill Thumbnail Clipping in Nordic Frost
    OutlineBadge::BadgeConfig cfgNordic;
    cfgNordic.activeTheme = LeapKTheme::findThemeById(QStringLiteral("nordic-frost"));
    cfgNordic.windowShowThumbnail = true;
    cfgNordic.windowThumbnailWidth = 56;
    cfgNordic.windowThumbnailHeight = 40;
    cfgNordic.windowBadgeSize = 28;

    // Solid magenta thumbnail so any leak is unmistakable
    QImage magentaThumb(56, 40, QImage::Format_ARGB32_Premultiplied);
    magentaThumb.fill(QColor(255, 0, 255));

    // Measure width with pill shape
    const qreal pillW = OutlineBadge::computeBadgeWidth(cfgNordic, 28, QString(), QString(), true, false);
    assert(pillW >= 85); // Includes thumbnail + end cap padding for pill capsule

    // Render pill badge with thumbnail
    const QImage pillBadge = OutlineBadge::renderBadgeImage(cfgNordic, 'N', QColor(35, 38, 41), QColor(), false, 28, 1.0, QString(), QIcon(), magentaThumb);
    assert(!pillBadge.isNull());

    // Corner pixels of the pill bounding rectangle MUST be 100% transparent (alpha == 0)
    // If the thumbnail or rect was not clipped to pillPath, these corners would have color!
    assert(pillBadge.pixelColor(0, 0).alpha() == 0);
    assert(pillBadge.pixelColor(pillBadge.width() - 1, 0).alpha() == 0);
    assert(pillBadge.pixelColor(0, pillBadge.height() - 1).alpha() == 0);
    assert(pillBadge.pixelColor(pillBadge.width() - 1, pillBadge.height() - 1).alpha() == 0);

    // 2. Test Nordic Frost Light Theme Background (not black #232629!)
    // When unmarked window color (#232629 from kwinrc) is passed, effectiveBg MUST resolve to white themeBgNormal (#ffffff)
    const QColor samplePillBg = pillBadge.pixelColor(8, pillBadge.height() / 2);
    assert(samplePillBg.red() > 220 && samplePillBg.green() > 220 && samplePillBg.blue() > 220);

    // 3. Test Nordic Frost HUD Card Light Background
    const QImage hudNordic = OutlineBadge::renderOffscreenTargetPill(cfgNordic, 'N', QColor(35, 38, 41), QColor(),
                                                                    QStringLiteral("Desk 1"), QStringLiteral("Kate"), 36, 1.0,
                                                                    QString(), QIcon(), QImage(), false);
    assert(!hudNordic.isNull());
    const QColor sampleHudBg = hudNordic.pixelColor(hudNordic.width() / 2, hudNordic.height() / 2);
    assert(sampleHudBg.red() > 220 && sampleHudBg.green() > 220 && sampleHudBg.blue() > 220);

    // 4. Test Cyberpunk Neon Deep Violet Card Background
    OutlineBadge::BadgeConfig cfgCyber;
    cfgCyber.activeTheme = LeapKTheme::findThemeById(QStringLiteral("cyberpunk-neon"));
    const QImage hudCyber = OutlineBadge::renderOffscreenTargetPill(cfgCyber, 'C', QColor(35, 38, 41), QColor(),
                                                                  QStringLiteral("Desk 1"), QStringLiteral("Firefox"), 36, 1.0,
                                                                  QString(), QIcon(), QImage(), false);
    assert(!hudCyber.isNull());
    const QColor cyberBg = hudCyber.pixelColor(hudCyber.width() / 2, hudCyber.height() / 2);
    // Deep neon violet #160d33 has blue > green and red > green
    assert(cyberBg.blue() > cyberBg.green() && cyberBg.red() > cyberBg.green());

    // 5. Test Retro Terminal CRT Forest Green Card Background
    OutlineBadge::BadgeConfig cfgTerm;
    cfgTerm.activeTheme = LeapKTheme::findThemeById(QStringLiteral("retro-terminal"));
    const QImage hudTerm = OutlineBadge::renderOffscreenTargetPill(cfgTerm, 'T', QColor(35, 38, 41), QColor(),
                                                                 QStringLiteral("Desk 1"), QStringLiteral("Terminal"), 36, 1.0,
                                                                 QString(), QIcon(), QImage(), false);
    assert(!hudTerm.isNull());
    const QColor termBg = hudTerm.pixelColor(hudTerm.width() / 2, hudTerm.height() / 2);
    // Dark CRT green #08200d has green > red and green > blue
    assert(termBg.green() > termBg.red() && termBg.green() > termBg.blue());
}

void testSubLeapTargetDistribution()
{
    using OutlineBadge::BadgeConfig;
    using OutlineBadge::SubLeapCandidate;
    using OutlineBadge::classifySubLeapTarget;

    // 1. Group disambiguation with hudIncludeAll = true and hudGroupWindows = true (The user's configuration)
    BadgeConfig cfg;
    cfg.hudIncludeAll = true;
    cfg.hudGroupWindows = true;
    cfg.windowBadgesEnabled = true;

    // Window 1: Top/active terminal (unobscured)
    SubLeapCandidate win1;
    win1.letter = 'T';
    win1.isOnCurrentDesktop = true;
    win1.isMinimized = false;
    win1.isObscured = false;
    win1.isActiveWindow = true;

    // Window 2: Middle terminal (obscured behind active)
    SubLeapCandidate win2;
    win2.letter = 'R';
    win2.isOnCurrentDesktop = true;
    win2.isMinimized = false;
    win2.isObscured = true;
    win2.isActiveWindow = false;

    // Window 3: Bottom terminal (obscured behind others)
    SubLeapCandidate win3;
    win3.letter = 'Y';
    win3.isOnCurrentDesktop = true;
    win3.isMinimized = false;
    win3.isObscured = true;
    win3.isActiveWindow = false;

    auto res1 = classifySubLeapTarget(win1, cfg);
    auto res2 = classifySubLeapTarget(win2, cfg);
    auto res3 = classifySubLeapTarget(win3, cfg);

    // All 3 terminals MUST be included in the HUD!
    assert(res1.addToHud);
    assert(res2.addToHud);
    assert(res3.addToHud);

    // Visible window gets on-screen badge; obscured windows do not
    assert(res1.addToOnscreen);
    assert(!res2.addToOnscreen);
    assert(!res3.addToOnscreen);

    // 2. Disambiguation with minimized and cross-desktop instances
    SubLeapCandidate winMin;
    winMin.letter = 'M';
    winMin.isMinimized = true;

    SubLeapCandidate winOtherDesk;
    winOtherDesk.letter = 'O';
    winOtherDesk.isOnCurrentDesktop = false;

    auto resMin = classifySubLeapTarget(winMin, cfg);
    auto resOther = classifySubLeapTarget(winOtherDesk, cfg);
    assert(resMin.addToHud);
    assert(!resMin.addToOnscreen);
    assert(resOther.addToHud);
    assert(!resOther.addToOnscreen);

    // 3. Window badges disabled entirely
    BadgeConfig cfgNoWindowBadges;
    cfgNoWindowBadges.windowBadgesEnabled = false;
    auto resNoBadges = classifySubLeapTarget(win1, cfgNoWindowBadges);
    assert(resNoBadges.addToHud);
    assert(!resNoBadges.addToOnscreen);

    // 4. Stash mode active
    BadgeConfig cfgDefault;
    cfgDefault.hudIncludeAll = false;
    cfgDefault.hudGroupWindows = false;
    auto resStash = classifySubLeapTarget(win1, cfgDefault, true);
    assert(resStash.addToHud);

    // 5. Active window when hudIncludeAll is false
    BadgeConfig cfgNoIncludeAll;
    cfgNoIncludeAll.hudIncludeAll = false;
    cfgNoIncludeAll.hudGroupWindows = false;
    cfgNoIncludeAll.windowBadgesEnabled = true;
    auto resActive = classifySubLeapTarget(win1, cfgNoIncludeAll);
    assert(!resActive.addToHud);
    assert(resActive.addToOnscreen);
}

void testTilingHudComponents()
{
    using OutlineBadge::BadgeConfig;
    using OutlineBadge::renderTilingPresetPill;
    using OutlineBadge::computeTilingPresetPillSize;
    using OutlineBadge::renderHudActionHintBar;
    using OutlineBadge::renderHudModeHeader;

    BadgeConfig cfg;
    const auto presets = LeapKTiling::defaultPresets();

    // 1. computeTilingPresetPillSize and renderTilingPresetPill for Two Columns
    const QSizeF sz = computeTilingPresetPillSize(cfg, presets[0], 1.0);
    assert(sz.width() > 100);
    assert(sz.height() >= 30);

    const QImage img = renderTilingPresetPill(cfg, presets[0], 1.0, false);
    assert(!img.isNull());
    assert(img.width() == qRound(sz.width()));
    assert(img.height() == qRound(sz.height()));

    // 2. Float action preset pill
    const QImage imgFloat = renderTilingPresetPill(cfg, presets[5], 1.0, false);
    assert(!imgFloat.isNull());

    // 3. Tiling Hint Bar
    const QImage hintBar = renderHudActionHintBar(1.0, false, 0, QString(), QColor(), false, false, false, false, 0.0, 0, LeapKTheme::Theme(), true);
    assert(!hintBar.isNull());
    assert(hintBar.width() > 200);

    // 4. Tiling Header
    const QImage header = renderHudModeHeader(1.0, false, QString(), QColor(), 0, {}, -1, false, QString(), false, false, 0, false, QString(), 1, 0, 44, 0, LeapKTheme::Theme(), nullptr, true, presets.size());
    assert(!header.isNull());
    assert(header.width() > 200);

    // 5. Floating Pill rendering for Toast and Edit Hint Bar
    using OutlineBadge::renderFloatingPillImage;
    const QString toastMsg = QStringLiteral("▤ Layout updated: [K] KDE Custom  •  Press [Ctrl+S] in edit mode to save");
    const QImage imgToast = renderFloatingPillImage(toastMsg, 1.0, QColor(20, 24, 32, 240), QColor(245, 245, 250), 12);
    assert(!imgToast.isNull());
    assert(imgToast.width() > 300); // Un-truncated, full width measured
    assert(imgToast.height() >= 26);

    const QString editHint = QStringLiteral("[H/←: Narrower  L/→: Wider  K/↑: Shorter  J/↓: Taller]  •  [+/-: Size]  •  [Ctrl+S: Save layout]  •  [Letters: Swap]  •  [Enter: Done]");
    const QImage imgEditHint = renderFloatingPillImage(editHint, 1.0, QColor(20, 24, 32, 240), QColor(245, 245, 250), 12);
    assert(!imgEditHint.isNull());
    assert(imgEditHint.width() > 500); // Full hint bar without 160px truncation!

    const QImage imgEditBadge = renderFloatingPillImage(QStringLiteral("EDIT"), 1.0, QColor(0, 160, 220), Qt::white, 14);
    assert(!imgEditBadge.isNull());
    assert(imgEditBadge.width() >= 40);
    assert(imgEditBadge.height() >= 24);

    const QImage imgSwapBadge = renderFloatingPillImage(QStringLiteral("A"), 1.0, QColor(0, 122, 255), Qt::white, 20);
    assert(!imgSwapBadge.isNull());
    assert(imgSwapBadge.width() >= imgSwapBadge.height()); // Circular or rounded pill
    assert(imgSwapBadge.height() >= 30);

    // HiDPI scale check
    const QImage imgToast2x = renderFloatingPillImage(toastMsg, 2.0, QColor(20, 24, 32, 240), QColor(245, 245, 250), 12);
    assert(!imgToast2x.isNull());
    assert(imgToast2x.width() > imgToast.width());

    // 6. Theme integration in Floating Pill (shapes: chamfered, sharp; theme colors)
    LeapKTheme::Theme customTheme;
    customTheme.windowBadge.shape = QStringLiteral("chamfered");
    customTheme.hudContainer.shape = QStringLiteral("sharp");
    customTheme.tokens[QStringLiteral("accentColor")] = QStringLiteral("#00ffff");
    customTheme.tokens[QStringLiteral("bgSurface")] = QStringLiteral("#111827");

    const QImage imgChamferBadge = renderFloatingPillImage(QStringLiteral("B"), 1.0, QColor(), QColor(), 20, 0.0, customTheme);
    assert(!imgChamferBadge.isNull());
    assert(imgChamferBadge.width() >= 30);
    assert(imgChamferBadge.height() >= 30);

    const QImage imgSharpHint = renderFloatingPillImage(editHint, 1.0, QColor(), QColor(), 12, 0.0, customTheme);
    assert(!imgSharpHint.isNull());
    assert(imgSharpHint.width() > 500);
}

void testBadgePreviewDismissHitTesting()
{
    auto isInside = [](bool active, bool showWin, bool showHud,
                       const QList<QRectF> &winRects,
                       const QRectF &hudBounds,
                       const QRectF &closeBtn,
                       const QRectF &header,
                       const QRectF &hintBar,
                       const QList<QRectF> &pillRects,
                       const QPointF &pos) -> bool {
        if (!active) {
            return false;
        }
        if (showWin) {
            for (const QRectF &r : winRects) {
                if (r.isValid() && r.contains(pos)) {
                    return true;
                }
            }
        }
        if (showHud) {
            if (closeBtn.isValid() && closeBtn.contains(pos)) {
                return true;
            }
            if (header.isValid() && header.contains(pos)) {
                return true;
            }
            if (hintBar.isValid() && hintBar.contains(pos)) {
                return true;
            }
            if (hudBounds.isValid() && hudBounds.contains(pos)) {
                return true;
            }
            for (const QRectF &r : pillRects) {
                if (r.isValid() && r.contains(pos)) {
                    return true;
                }
            }
        }
        return false;
    };

    const QRectF winBadge(100, 100, 40, 40);
    const QRectF hudDock(300, 800, 600, 80);
    const QRectF closeBtn(880, 805, 18, 18);
    const QRectF header(300, 760, 600, 36);
    const QRectF hintBar(300, 885, 600, 30);
    const QList<QRectF> pills = { QRectF(320, 810, 120, 60), QRectF(460, 810, 120, 60) };

    // 1. Inactive preview: nothing should hit
    assert(!isInside(false, true, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(110, 110)));
    assert(!isInside(false, true, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(350, 820)));

    // 2. Active window badges preview only
    assert(isInside(true, true, false, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(110, 110)));
    assert(!isInside(true, true, false, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(350, 820)));
    assert(!isInside(true, true, false, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(90, 90)));

    // 3. Active HUD preview only
    assert(!isInside(true, false, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(110, 110)));
    assert(isInside(true, false, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(350, 820)));
    assert(isInside(true, false, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(885, 810)));
    assert(isInside(true, false, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(350, 770)));
    assert(isInside(true, false, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(350, 895)));
    assert(!isInside(true, false, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(200, 200)));

    // 4. Both active
    assert(isInside(true, true, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(110, 110)));
    assert(isInside(true, true, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(350, 820)));
    assert(!isInside(true, true, true, {winBadge}, hudDock, closeBtn, header, hintBar, pills, QPointF(50, 50)));
}

void testFixedLetterColorsInBadges()
{
    using OutlineBadge::renderOffscreenTargetPill;
    using OutlineBadge::renderBadgeImage;
    using OutlineBadge::BadgeConfig;

    BadgeConfig cfg;
    cfg.fixedLetterColors = true;

    // 1. Unmarked HUD pill renders cleanly with fixed letter colors
    const QImage pillUnmarkedA = renderOffscreenTargetPill(cfg, QLatin1Char('A'), QColor(), QColor(),
                                                          QStringLiteral("Desk 1"), QStringLiteral("Dolphin"), 44, 1.0);
    assert(!pillUnmarkedA.isNull());

    const QImage pillUnmarkedZ = renderOffscreenTargetPill(cfg, QLatin1Char('Z'), QColor(), QColor(),
                                                          QStringLiteral("Desk 1"), QStringLiteral("Kate"), 44, 1.0);
    assert(!pillUnmarkedZ.isNull());

    // 2. Marked HUD pill preserves custom mark color
    const QColor markPink(QStringLiteral("#FF007F"));
    const QImage pillMarked = renderOffscreenTargetPill(cfg, QLatin1Char('A'), markPink, Qt::white,
                                                        QStringLiteral("Desk 1"), QStringLiteral("Terminal"), 44, 1.0,
                                                        QStringLiteral("Dev"), QIcon(), QImage(), /*isMarked*/ true);
    assert(!pillMarked.isNull());

    // 3. Window badges (renderBadgeImage) with fixedLetterColors
    const QImage badgeUnmarked = renderBadgeImage(cfg, QLatin1Char('S'), QColor(35, 38, 41), QColor(), false, 28, 1.0);
    assert(!badgeUnmarked.isNull());

    const QImage badgeMarked = renderBadgeImage(cfg, QLatin1Char('S'), markPink, Qt::white, false, 28, 1.0,
                                               QString(), QIcon(), QImage(), QString(), /*isCustomMarkColor*/ true);
    assert(!badgeMarked.isNull());

    std::cout << "testFixedLetterColorsInBadges PASSED\n";
}

void testMultiInstanceWindowGrouping()
{
    // Mock simulation of window candidate grouping algorithm
    struct MockWindow {
        quintptr id;
        QString appClass;
        QString caption;
    };

    QList<MockWindow> candidates = {
        {1, QStringLiteral("vivaldi-stable"), QStringLiteral("Vivaldi Window 1")},
        {2, QStringLiteral("vivaldi-stable"), QStringLiteral("Vivaldi Window 2")},
        {3, QStringLiteral("vivaldi-stable"), QStringLiteral("Vivaldi Window 3")},
        {4, QStringLiteral("vivaldi-stable"), QStringLiteral("Vivaldi Window 4")},
        {5, QStringLiteral("org.kde.dolphin"), QStringLiteral("Downloads - Dolphin")},
        {6, QStringLiteral("org.kde.dolphin"), QStringLiteral("Home - Dolphin")},
        {7, QStringLiteral("org.kde.kate"), QStringLiteral("CMakeLists.txt - Kate")}
    };

    // Mode A: Group multi-instance windows (hudGroupWindows == true)
    {
        QMap<QString, QList<MockWindow>> appGroups;
        QList<QString> appOrder;
        for (const auto &w : candidates) {
            const QString app = w.appClass.split(QLatin1Char(' ')).first().toLower();
            if (!appGroups.contains(app)) {
                appOrder.append(app);
            }
            appGroups[app].append(w);
        }

        assert(appOrder.size() == 3);
        assert(appGroups[QStringLiteral("vivaldi-stable")].size() == 4);
        assert(appGroups[QStringLiteral("org.kde.dolphin")].size() == 2);
        assert(appGroups[QStringLiteral("org.kde.kate")].size() == 1);

        QMap<QChar, QList<MockWindow>> groupJumpLetters;
        QMap<quintptr, QChar> windowToGroupLetter;
        QMap<quintptr, QChar> windowToDirectLetter;
        QSet<QChar> assignedLetters;
        const QString pool = QStringLiteral("ASDFGHJKLQWERTYUIOPZXCVBNM");
        int poolIdx = 0;
        auto nextFree = [&]() -> QChar {
            while (poolIdx < pool.length() && assignedLetters.contains(pool.at(poolIdx))) poolIdx++;
            if (poolIdx < pool.length()) {
                QChar c = pool.at(poolIdx++);
                assignedLetters.insert(c);
                return c;
            }
            return QChar();
        };

        for (const QString &app : appOrder) {
            const auto &winList = appGroups.value(app);
            if (winList.size() > 1) {
                QChar gKey;
                if (!app.isEmpty() && app.at(0).isLetter()) {
                    QChar pref = app.at(0).toUpper();
                    if (!assignedLetters.contains(pref) && pool.contains(pref)) {
                        gKey = pref;
                        assignedLetters.insert(gKey);
                    }
                }
                if (gKey.isNull()) gKey = nextFree();
                groupJumpLetters[gKey] = winList;
                for (const auto &w : winList) {
                    windowToGroupLetter[w.id] = gKey;
                    windowToDirectLetter[w.id] = gKey;
                }
            } else {
                QChar direct = nextFree();
                for (const auto &w : winList) {
                    windowToDirectLetter[w.id] = direct;
                    windowToGroupLetter[w.id] = direct;
                }
            }
        }

        // Vivaldi group has key 'V' and 4 windows
        assert(groupJumpLetters.contains(QChar('V')));
        assert(groupJumpLetters.value(QChar('V')).size() == 4);
        for (int i = 1; i <= 4; ++i) {
            assert(windowToGroupLetter.value(i) == QChar('V'));
            assert(windowToDirectLetter.value(i) == QChar('V'));
        }

        // In Mode A HUD dock, groupCount for Vivaldi card is 4
        OutlineBadge::BadgeConfig cfg;
        cfg.hudGroupWindows = true;
        const int vivaldiCount = groupJumpLetters.value(QChar('V')).size();
        assert(vivaldiCount == 4);
        const QImage pillGroupA = OutlineBadge::renderOffscreenTargetPill(cfg, QChar('V'), QColor(52, 152, 219), Qt::white,
                                                                         QStringLiteral("Desk 1"), QStringLiteral("Vivaldi"), 36, 1.0,
                                                                         QString(), QIcon(), QImage(), false, QString(), false, vivaldiCount);
        assert(!pillGroupA.isNull());
    }

    // Mode B: Show all windows directly (hudGroupWindows == false)
    {
        OutlineBadge::BadgeConfig cfgB;
        cfgB.hudGroupWindows = false;

        // Group container frame with tab is rendered behind pills in Mode B
        const QSizeF frameSize(480.0, 90.0);
        const QImage frameImg = OutlineBadge::renderGroupContainerFrame(frameSize, QChar('V'), QColor(52, 152, 219),
                                                                        QStringLiteral("Vivaldi"), 4, 1.0);
        assert(!frameImg.isNull());
        assert(frameImg.width() == 480);
    }

    std::cout << "testMultiInstanceWindowGrouping PASSED\n";
}

void testHudUniformGridAndActiveElevation()
{
    OutlineBadge::BadgeConfig cfg;
    cfg.hudShowThumbnail = true;
    cfg.hudThumbnailWidth = 140;
    cfg.hudThumbnailHeight = 80;
    cfg.hudCardUniformWidth = true;
    cfg.hudActiveScale = 1.25;

    // Window 1: 16:9 thumbnail
    const QSize thumb16_9(1920, 1080);
    const QSizeF sz1 = OutlineBadge::computeHudPillSize(cfg, QString(), QStringLiteral("Test Window"), 44, 1.0, QString(), false, true, thumb16_9);

    // Window 2: 4:3 thumbnail
    const QSize thumb4_3(1024, 768);
    const QSizeF sz2 = OutlineBadge::computeHudPillSize(cfg, QString(), QStringLiteral("Short"), 44, 1.0, QString(), false, true, thumb4_3);

    // Window 3: Tall vertical window (e.g. 9:16 terminal or chat)
    const QSize thumbVertical(600, 1200);
    const QSizeF sz3 = OutlineBadge::computeHudPillSize(cfg, QString(), QStringLiteral("Telegram"), 44, 1.0, QString(), false, true, thumbVertical);

    // Uniform container height and width: all cards in uniform grid mode MUST have exact same dimensions
    assert(sz1.height() == sz2.height());
    assert(sz1.height() == sz3.height());
    assert(sz1.width() == sz2.width());
    assert(sz1.width() == sz3.width());

    // Render cards with selected highlight and verify dimensions
    QImage mockThumb(1920, 1080, QImage::Format_ARGB32_Premultiplied);
    mockThumb.fill(QColor(40, 60, 90));
    const QImage cardNormal = OutlineBadge::renderOffscreenTargetPill(cfg, QChar('A'), QColor(35, 38, 41), QColor(255, 255, 255),
                                                                    QString(), QStringLiteral("Test Window"), 44, 1.0, QString(),
                                                                    QIcon(), mockThumb, false, QString(), false, 0, false, false, false, false);
    assert(!cardNormal.isNull());
    assert(cardNormal.width() == qRound(sz1.width()));
    assert(cardNormal.height() == qRound(sz1.height()));

    const QImage cardSelected = OutlineBadge::renderOffscreenTargetPill(cfg, QChar('A'), QColor(35, 38, 41), QColor(255, 255, 255),
                                                                      QString(), QStringLiteral("Test Window"), 44, 1.0, QString(),
                                                                      QIcon(), mockThumb, false, QString(), false, 0, false, false, false, true);
    assert(!cardSelected.isNull());
    assert(cardSelected.width() == cardNormal.width());
    assert(cardSelected.height() == cardNormal.height());

    // Elevation drop shadow rendering
    const QImage shadowImg = OutlineBadge::renderHudElevationShadow(sz1, 1.0, cfg.cornerRadius, 24.0);
    assert(!shadowImg.isNull());
    assert(shadowImg.width() == qRound(sz1.width() + 48.0));
    assert(shadowImg.height() == qRound(sz1.height() + 48.0));

    // Active scale magnification
    const qreal activeW = sz1.width() * cfg.hudActiveScale;
    const qreal activeH = sz1.height() * cfg.hudActiveScale;
    assert(activeW > sz1.width());
    assert(activeH > sz1.height());
    assert(qAbs(activeW - sz1.width() * 1.25) < 0.001);

    std::cout << "testHudUniformGridAndActiveElevation PASSED\n";
}

void testHudMonitorLabelAndHighlightOverlay()
{
    OutlineBadge::BadgeConfig cfg;
    cfg.hudShowThumbnail = true;
    cfg.hudThumbnailWidth = 160;
    cfg.hudThumbnailHeight = 96;
    cfg.hudPosition = 0;

    QImage mockThumb(160, 96, QImage::Format_RGBA8888);
    mockThumb.fill(QColor(20, 28, 40));

    const QSizeF szNoMon = OutlineBadge::computeHudPillSize(cfg, QStringLiteral("Current Desktop"), QStringLiteral("Browser"),
                                                             36, 1.0, QString(), false, true, mockThumb.size(),
                                                             QString(), false, 0, false, false, false, QString());
    const QSizeF szWithMon = OutlineBadge::computeHudPillSize(cfg, QStringLiteral("Current Desktop"), QStringLiteral("Browser"),
                                                               36, 1.0, QString(), false, true, mockThumb.size(),
                                                               QString(), false, 0, false, false, false, QStringLiteral("M2 · DP-1"));
    assert(qRound(szWithMon.width()) == qRound(szNoMon.width()));
    assert(qRound(szWithMon.height()) == qRound(szNoMon.height()));

    const QImage thumbCard = OutlineBadge::renderOffscreenTargetPill(
        cfg, QLatin1Char('V'), QColor(35, 38, 41), Qt::white,
        QStringLiteral("Current Desktop"), QStringLiteral("Browser"), 36, 1.0, QString(),
        QIcon(), mockThumb, false, QString(), false, 0, false, false, false, false,
        QStringLiteral("M2 · DP-1"), 1);
    assert(!thumbCard.isNull());
    assert(thumbCard.width() == qRound(szWithMon.width()));
    assert(thumbCard.height() == qRound(szWithMon.height()));

    // Verify amber accent pixel for monitor index 1 was drawn in the bottom-right thumbnail corner
    bool foundAmberMonitorPixel = false;
    for (int y = thumbCard.height() - 40; y < thumbCard.height() - 6; ++y) {
        for (int x = thumbCard.width() - 95; x < thumbCard.width() - 6; ++x) {
            const QColor col = thumbCard.pixelColor(x, y);
            if (col.red() > 210 && col.green() > 130 && col.blue() < 50 && col.alpha() > 180) {
                foundAmberMonitorPixel = true;
                break;
            }
        }
        if (foundAmberMonitorPixel) break;
    }
    assert(foundAmberMonitorPixel);

    // Compact card without thumbnail widens cleanly to host the inline monitor pill
    OutlineBadge::BadgeConfig compactCfg = cfg;
    compactCfg.hudShowThumbnail = false;
    const QSizeF compactNoMon = OutlineBadge::computeHudPillSize(compactCfg, QStringLiteral("Current Desktop"), QStringLiteral("Terminal"),
                                                                  32, 1.0, QString(), false, false, QSize(),
                                                                  QString(), false, 0, false, false, false, QString());
    const QSizeF compactWithMon = OutlineBadge::computeHudPillSize(compactCfg, QStringLiteral("Current Desktop"), QStringLiteral("Terminal"),
                                                                    32, 1.0, QString(), false, false, QSize(),
                                                                    QString(), false, 0, false, false, false, QStringLiteral("M1 · eDP-1"));
    assert(compactWithMon.width() > compactNoMon.width());
    const QImage compactCard = OutlineBadge::renderOffscreenTargetPill(
        compactCfg, QLatin1Char('T'), QColor(35, 38, 41), Qt::white,
        QStringLiteral("Current Desktop"), QStringLiteral("Terminal"), 32, 1.0, QString(),
        QIcon(), QImage(), false, QString(), false, 0, false, false, false, false,
        QStringLiteral("M1 · eDP-1"), 0);
    assert(compactCard.width() == qRound(compactWithMon.width()));

    // Verify GPU selection highlight overlay dimensions and transparent center
    const QImage hl = OutlineBadge::renderHudCardHighlightOverlay(szWithMon, cfg, 1.0);
    assert(!hl.isNull());
    assert(hl.width() == qRound(szWithMon.width()));
    assert(hl.height() == qRound(szWithMon.height()));
    assert(hl.pixelColor(hl.width() / 2, hl.height() / 2).alpha() == 0);

    std::cout << "testHudMonitorLabelAndHighlightOverlay PASSED\n";
}

void testShortcutLeaderAndDynamicHudLabels()
{
    using namespace LeapKShortcutLeader;

    // 1. Auto-resolution from Launch Shortcut sequences
    assert(resolveActiveLeader(HudLeaderMode::Auto, {QKeySequence(Qt::META | Qt::Key_Space)}) == ActiveLeader::Meta);
    assert(resolveActiveLeader(HudLeaderMode::Auto, {QKeySequence(Qt::ALT | Qt::Key_Space)}) == ActiveLeader::Alt);
    assert(resolveActiveLeader(HudLeaderMode::Auto, {QKeySequence(Qt::CTRL | Qt::Key_Space)}) == ActiveLeader::Ctrl);
    assert(resolveActiveLeader(HudLeaderMode::Auto, {}) == ActiveLeader::Meta);

    // 2. Explicit overrides ignore launch shortcut
    assert(resolveActiveLeader(HudLeaderMode::Alt, {QKeySequence(Qt::META | Qt::Key_Space)}) == ActiveLeader::Alt);
    assert(resolveActiveLeader(HudLeaderMode::Meta, {QKeySequence(Qt::ALT | Qt::Key_Space)}) == ActiveLeader::Meta);

    // 3. Config string resolution (kglobalshortcutsrc format)
    assert(resolveLeaderFromShortcutConfigValue(QStringLiteral("Alt+Space,Meta+Space,LeapK: Jump to Window")) == ActiveLeader::Alt);
    assert(resolveLeaderFromShortcutConfigValue(QStringLiteral("Ctrl+Space,Meta+Space,LeapK: Jump to Window")) == ActiveLeader::Ctrl);
    assert(resolveLeaderFromShortcutConfigValue(QStringLiteral("none,Meta+Space,LeapK: Jump to Window")) == ActiveLeader::Meta);

    // 4. Secondary modifier swap avoids conflicts when Alt is leader
    assert(resolveSecondaryActionMod(ActiveLeader::Meta) == ActiveLeader::Alt);
    assert(secondaryActionModDisplayName(ActiveLeader::Meta) == QStringLiteral("Alt"));
    assert(resolveSecondaryActionMod(ActiveLeader::Alt) == ActiveLeader::Meta);
    assert(secondaryActionModDisplayName(ActiveLeader::Alt) == QStringLiteral("Meta"));
    assert(resolveSecondaryActionMod(ActiveLeader::Ctrl) == ActiveLeader::Alt);

    // 5. Key matching: AltGr must NEVER count as Alt leader (Polish/international diacritics)
    assert(isLeaderKey(Qt::Key_Alt, ActiveLeader::Alt) == true);
    assert(isLeaderKey(Qt::Key_AltGr, ActiveLeader::Alt) == false);
    assert(isLeaderKey(Qt::Key_Mode_switch, ActiveLeader::Alt) == false);
    assert(isLeaderKey(Qt::Key_Meta, ActiveLeader::Meta) == true);
    assert(isLeaderKey(Qt::Key_Super_L, ActiveLeader::Meta) == true);
    assert(isLeaderKey(Qt::Key_Control, ActiveLeader::Ctrl) == true);

    assert(isLeaderModifierHeld(Qt::AltModifier, ActiveLeader::Alt) == true);
    assert(isLeaderModifierHeld(Qt::AltModifier | Qt::GroupSwitchModifier, ActiveLeader::Alt) == false);

    // 6. Pure leader-only and secondary-action modifier predicates
    assert(isLeaderOnly(Qt::AltModifier, ActiveLeader::Alt) == true);
    assert(isLeaderOnly(Qt::AltModifier | Qt::ShiftModifier, ActiveLeader::Alt) == false);
    assert(isLeaderOnly(Qt::AltModifier | Qt::MetaModifier, ActiveLeader::Alt) == false);
    assert(isSecondaryActionModActive(Qt::MetaModifier, ActiveLeader::Alt) == true);
    assert(isSecondaryActionModActive(Qt::AltModifier, ActiveLeader::Alt) == false);
    assert(isSecondaryActionModActive(Qt::AltModifier, ActiveLeader::Meta) == true);
    assert(isSecondaryActionModActive(Qt::AltModifier | Qt::GroupSwitchModifier, ActiveLeader::Meta) == false);

    // 7. Dynamic HUD hint bar, header, and cheat sheet rendering with Alt leader + Meta secondary
    const QImage altHint = OutlineBadge::renderHudActionHintBar(
        1.0, false, 0, QString(), QColor(), false, false, false, false,
        0.0, 0, LeapKTheme::Theme(), false, false, false, 2, false, false, false,
        QStringLiteral("Alt"), QStringLiteral("Meta"));
    assert(!altHint.isNull());
    assert(altHint.width() > 200);

    const QImage altHeader = OutlineBadge::renderHudModeHeader(
        1.0, false, QString(), QColor(), 0, {}, 1, false, QString(), true, false, 0,
        false, QString(), 1, 0, 44, 0, LeapKTheme::Theme(), nullptr, false, 0, nullptr, false, false,
        QStringLiteral("Alt"), QStringLiteral("Meta"));
    assert(!altHeader.isNull());
    assert(altHeader.width() > 200);

    const QImage altOverlay = OutlineBadge::renderHudMetaOverlayImage(
        1.0, LeapKTheme::Theme(), false, false, false, false, false, false, false, 0, false, true,
        QStringLiteral("Alt"));
    assert(!altOverlay.isNull());
    assert(altOverlay.width() > 200);

    std::cout << "testShortcutLeaderAndDynamicHudLabels PASSED\n";
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    testLetterAllocation();
    testBadgeRendering();
    testBadgePositioning();
    testRandomMarkColor();
    testOffscreenTargetPill();
    testContrastCalculation();
    testSmartAccentExtraction();
    testComputeHudPillPositions();
    testIconAndThumbnailBadges();
    testBadgeConfigAndStyling();
    testAutoContrastTypography();
    testWindowPreviewOnWindowBadges();
    testHudMarkColorModes();
    testHudPositionsAndThumbnailLayout();
    testIndependentWindowAndHudBadges();
    testRecentBadgeAndIncludeAll();
    testHudBadgeOcclusionAvoidance();
    testBackgroundWindowBadgeOcclusionAvoidance();
    testWindowBadgesEnabledConfig();
    testHudWindowGroupingAndFrames();
    testHudActionHintBar();
    testHudModeHeader();
    testStashBadgeStyling();
    testPinDotBadgeAspectAndContrast();
    testCursorWarpCalculation();
    testAudioIndicatorRendering();
    testSearchModeRendering();
    testPillThumbnailClippingAndThemes();
    testSubLeapTargetDistribution();
    testTilingHudComponents();
    testBadgePreviewDismissHitTesting();
    testFixedLetterColorsInBadges();
    testMultiInstanceWindowGrouping();
    testHudUniformGridAndActiveElevation();
    testHudMonitorLabelAndHighlightOverlay();
    testShortcutLeaderAndDynamicHudLabels();

    std::cout << "All badge tests passed successfully." << std::endl;
    return 0;
}
