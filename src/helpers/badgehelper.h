/*
    SPDX-FileCopyrightText: 2026 Grzegorz Malinowski
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <QColor>
#include <QDateTime>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QImage>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRandomGenerator>
#include <QRectF>
#include <QSizeF>
#include <QSvgRenderer>
#include <QString>
#include <QStringList>
#include <QSet>
#include <algorithm>
#include "ambilightalgorithm.h"
#include "themehelper.h"
#include "tilinghelper.h"
#include "workspacehelper.h"
#include "keyboardoverlayhelper.h"

namespace OutlineBadge
{

enum class BadgePosition {
    TopLeft = 0,
    Top = 1,
    TopRight = 2,
    Left = 3,
    Center = 4,
    Right = 5,
    BottomLeft = 6,
    Bottom = 7,
    BottomRight = 8
};

enum class HudMarkColorMode {
    DarkWithBadge = 0,
    FullMarkColor = 1,
    TintedMarkColor = 2
};

struct BadgeConfig {
    // Window Badges Sizing & Features
    int windowBadgeSize = 28;
    int jumpBadgeSize = 34;
    int windowIconSize = 20;
    int windowThumbnailSize = 56;
    int windowThumbnailWidth = 56;
    int windowThumbnailHeight = 32;
    int margin = 0;
    bool windowBadgesEnabled = true;
    bool windowShowIcon = false;
    bool windowShowThumbnail = false;
    int windowLetterFontSize = 0; // 0 = auto
    int windowLabelFontSize = 0; // 0 = auto

    // HUD Badges Sizing & Features
    int hudBadgeSize = 44;
    int hudIconSize = 26;
    int hudThumbnailSize = 140;
    int hudThumbnailWidth = 140;
    int hudThumbnailHeight = 80;
    bool hudCardUniformWidth = true;
    double hudActiveScale = 1.25;
    bool hudShowIcon = true;
    bool hudShowThumbnail = true;
    int hudLetterFontSize = 0; // 0 = auto
    int hudCaptionFontSize = 0; // 0 = auto
    int hudLocationFontSize = 0; // 0 = auto
    int hudNavFontSize = 0; // 0 = auto
    int hudHintsFontSize = 0; // 0 = auto
    bool hudShowHints = true;
    bool hudIncludeAll = false;
    bool hudGroupWindows = true;
    qreal hudGroupBorderWidth = 2.0;
    int hudGroupFontSize = 0; // 0 = auto
    int hudGroupCornerRadius = 8;
    bool hudGroupShaderEnabled = true;
    bool audioHudShaderEnabled = true;
    int badgeTimeout = 5;
    QString jumpRecentKey = QStringLiteral("Space");
    bool livePreviews = false;
    bool fixedLetterColors = true;

    // Theming Engine
    QString activeThemeId = QStringLiteral("default-breeze");
    QString activeThemeParamsJson;
    LeapKTheme::Theme activeTheme = LeapKTheme::builtInThemes().first();

    // Appearance
    QColor defaultBgColor = QColor(35, 38, 41, 255);
    int cornerRadius = 6;
    int opacityPercent = 92;
    int hudPosition = 0; // 0 = Bottom, 1 = Top, 2 = Left, 3 = Right
    int hudMarkColorMode = 0; // 0 = Dark card with mark border & badge, 1 = Full mark color, 2 = Tinted mark color

    // Features (Legacy / Fallback)
    bool showIcon = false;
    bool showThumbnail = false;
    int thumbnailSize = 56;

    // Typography (Global / Fallback)
    QString letterFontFamily;
    int letterFontSize = 0; // 0 = auto
    bool letterColorAuto = true;
    QColor letterColor = QColor(255, 255, 255);

    QString labelFontFamily;
    int labelFontSize = 0; // 0 = auto
    bool labelColorAuto = true;
    QColor labelUnmarkedColor = QColor(241, 196, 15);

    QString captionFontFamily;
    int captionFontSize = 0; // 0 = auto
    bool captionColorAuto = true;
    QColor captionColor = QColor(220, 225, 230);

    QString locationFontFamily;
    int locationFontSize = 0; // 0 = auto
    bool locationColorAuto = true;
    QColor locationColor = QColor(241, 196, 15);

    // Legacy Sizing Aliases
    int iconSize = 20;
    int thumbnailWidth = 56;
    int thumbnailHeight = 32;
};

struct SubLeapCandidate {
    QChar letter;
    bool isOnCurrentDesktop = true;
    bool isMinimized = false;
    bool isObscured = false;
    bool isTinyOrOffscreen = false;
    bool isPinned = false;
    bool isActiveWindow = false;
};

struct TargetDistributionResult {
    bool addToHud = false;
    bool addToOnscreen = false;
};

inline TargetDistributionResult classifySubLeapTarget(const SubLeapCandidate &cand, const BadgeConfig &cfg, bool isStashModeActive = false)
{
    const bool forceHud = cfg.hudIncludeAll || cfg.hudGroupWindows || !cfg.windowBadgesEnabled || isStashModeActive;

    const bool isVisibleOnscreen = cand.isOnCurrentDesktop && !cand.isMinimized && !cand.isTinyOrOffscreen && (!cand.isObscured || cand.isActiveWindow);

    TargetDistributionResult res;
    res.addToHud = forceHud || !isVisibleOnscreen || cand.isPinned;
    res.addToOnscreen = cfg.windowBadgesEnabled && cand.isOnCurrentDesktop && !cand.isMinimized && !cand.isTinyOrOffscreen && (cand.isActiveWindow || !cand.isObscured);

    return res;
}

inline const QString &preferredLetterPool()
{
    static const QString pool = QStringLiteral("ASDFJKLQWERTYUIOPZXCVBNM123456789");
    return pool;
}

inline qreal perceivedLuminance(const QColor &c)
{
    // Perceived luminance using ITU-R BT.601 coefficients
    return 0.299 * c.redF() + 0.587 * c.greenF() + 0.114 * c.blueF();
}

inline QColor contrastingTextColor(const QColor &bgColor)
{
    // Threshold ~0.53 corresponds to ~135 on a 0-255 scale.
    // If background is light (luminance > 0.53), black text ensures sharp contrast.
    // If background is dark (luminance <= 0.53), white text ensures sharp contrast.
    return (perceivedLuminance(bgColor) > 0.53) ? QColor(0, 0, 0) : QColor(255, 255, 255);
}

inline qreal contrastRatio(const QColor &c1, const QColor &c2)
{
    const qreal l1 = perceivedLuminance(c1);
    const qreal l2 = perceivedLuminance(c2);
    const qreal lighter = qMax(l1, l2);
    const qreal darker = qMin(l1, l2);
    return (lighter + 0.05) / (darker + 0.05);
}

inline QColor dynamicAudioSpeakerColor(const QColor &bgColor, const QColor &defaultColor = QColor(241, 196, 15))
{
    if (!bgColor.isValid() || bgColor.alpha() < 30) {
        return defaultColor;
    }

    // 1. If default yellow has adequate contrast (>= 3.0:1), use it
    if (contrastRatio(defaultColor, bgColor) >= 3.0) {
        return defaultColor;
    }

    // 2. Try dark amber / burnt orange to preserve warm audio tone on light backgrounds
    const QColor darkAmber(170, 85, 0);
    if (contrastRatio(darkAmber, bgColor) >= 3.2) {
        return darkAmber;
    }

    // 3. Fallback to maximum contrast between deep dark slate and pure white
    const QColor deepDark(18, 22, 28);
    const QColor brightWhite(255, 255, 255);
    return (contrastRatio(deepDark, bgColor) >= contrastRatio(brightWhite, bgColor)) ? deepDark : brightWhite;
}

inline QChar findNextAvailableLetter(const QList<QChar> &usedLetters)
{
    QSet<QChar> usedSet;
    for (const QChar &ch : usedLetters) {
        usedSet.insert(ch.toUpper());
    }

    const QString &pool = preferredLetterPool();
    for (int i = 0; i < pool.length(); ++i) {
        const QChar candidate = pool.at(i);
        if (!usedSet.contains(candidate)) {
            return candidate;
        }
    }
    return QLatin1Char('?');
}

inline void addThemedShapePath(QPainterPath &path, const QRectF &rect, const QString &shape, int cornerRadius, int chamferSize = 6)
{
    LeapKTheme::addThemedShapePath(path, rect, shape, cornerRadius, chamferSize);
}

inline void drawThemedShape(QPainter &p, const QRectF &rect, const QString &shape, int cornerRadius, int chamferSize = 6)
{
    LeapKTheme::drawThemedShape(p, rect, shape, cornerRadius, chamferSize);
}

inline bool isColorTooClose(const QColor &c1, const QColor &c2, qreal minHueDelta = 35.0, qreal minRgbDistance = 65.0)
{
    if (!c1.isValid() || !c2.isValid()) {
        return false;
    }
    const qreal dr = c1.red() - c2.red();
    const qreal dg = c1.green() - c2.green();
    const qreal db = c1.blue() - c2.blue();
    const qreal rgbDist = std::sqrt(dr * dr + dg * dg + db * db);
    if (rgbDist < minRgbDistance) {
        return true;
    }
    if (c1.saturationF() > 0.15 && c2.saturationF() > 0.15) {
        int h1 = c1.hue();
        int h2 = c2.hue();
        if (h1 >= 0 && h2 >= 0) {
            int diff = std::abs(h1 - h2);
            if (diff > 180) diff = 360 - diff;
            if (diff < minHueDelta) {
                return true;
            }
        }
    }
    return false;
}

inline QColor generateRandomMarkColor(const QList<QColor> &usedColors = {})
{
    static const QList<QColor> palette = {
        QColor(QStringLiteral("#e74c3c")), // Crimson Red
        QColor(QStringLiteral("#3498db")), // Sky Blue
        QColor(QStringLiteral("#2ecc71")), // Emerald Green
        QColor(QStringLiteral("#f1c40f")), // Sunflower Yellow
        QColor(QStringLiteral("#9b59b6")), // Amethyst Purple
        QColor(QStringLiteral("#e67e22")), // Tangerine Orange
        QColor(QStringLiteral("#1abc9c")), // Turquoise
        QColor(QStringLiteral("#ff3366")), // Hot Pink
        QColor(QStringLiteral("#00d2d3")), // Cyan
        QColor(QStringLiteral("#5f27cd")), // Deep Violet
        QColor(QStringLiteral("#ff9f43")), // Amber
        QColor(QStringLiteral("#10ac84")), // Aqua Mint
        QColor(QStringLiteral("#ee5253")), // Coral Red
        QColor(QStringLiteral("#54a0ff")), // Neon Blue
        QColor(QStringLiteral("#1dd1a1")), // Bright Teal
        QColor(QStringLiteral("#feca57"))  // Warm Yellow
    };

    QList<QColor> available;
    for (const QColor &col : palette) {
        bool collision = false;
        for (const QColor &used : usedColors) {
            if (isColorTooClose(col, used)) {
                collision = true;
                break;
            }
        }
        if (!collision) {
            available.append(col);
        }
    }

    if (!available.isEmpty()) {
        const int idx = QRandomGenerator::global()->bounded(available.size());
        return available.at(idx);
    }

    for (int attempt = 0; attempt < 16; ++attempt) {
        const int hue = QRandomGenerator::global()->bounded(360);
        const int sat = 210 + QRandomGenerator::global()->bounded(45);
        const int val = 220 + QRandomGenerator::global()->bounded(35);
        const QColor cand = QColor::fromHsv(hue, sat, val);
        bool collision = false;
        for (const QColor &used : usedColors) {
            if (isColorTooClose(cand, used)) {
                collision = true;
                break;
            }
        }
        if (!collision) {
            return cand;
        }
    }

    const int hue = QRandomGenerator::global()->bounded(360);
    const int sat = 210 + QRandomGenerator::global()->bounded(45);
    const int val = 220 + QRandomGenerator::global()->bounded(35);
    return QColor::fromHsv(hue, sat, val);
}

inline QColor extractSmartAccentFromImage(const QImage &image,
                                         qreal saturationLeveling = 0.65,
                                         qreal fallbackStrength = 0.50,
                                         qreal minBrightness = 0.25,
                                         qreal maxBrightness = 0.85)
{
    if (image.isNull()) {
        return QColor();
    }

    const QImage scaled = (image.width() == 32 && image.height() == 32 && image.format() == QImage::Format_RGBA8888)
        ? image
        : image.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGBA8888);

    OutlineAmbilight::Settings settings;
    settings.mode = OutlineAmbilight::Mode::Smart;
    settings.saturationLeveling = saturationLeveling;
    settings.fallbackStrength = fallbackStrength;
    settings.minBrightness = minBrightness;
    settings.maxBrightness = maxBrightness;
    settings.ensureContrast = false;
    settings.sampleWidth = scaled.width();
    settings.sampleHeight = scaled.height();

    return OutlineAmbilight::processRgbaSamples(scaled.constBits(), scaled.width() * scaled.height(), settings);
}

inline QRectF computeBadgeRect(const QRectF &geo, int position, qreal badgeWidth, qreal badgeHeight, qreal margin)
{
    qreal x = geo.left() + margin;
    qreal y = geo.top() + margin;

    switch (position) {
    case 0: // Top-Left
        x = geo.left() + margin;
        y = geo.top() + margin;
        break;
    case 1: // Top
        x = geo.left() + (geo.width() - badgeWidth) / 2.0;
        y = geo.top() + margin;
        break;
    case 2: // Top-Right
        x = geo.right() - margin - badgeWidth;
        y = geo.top() + margin;
        break;
    case 3: // Left
        x = geo.left() + margin;
        y = geo.top() + (geo.height() - badgeHeight) / 2.0;
        break;
    case 4: // Center
        x = geo.left() + (geo.width() - badgeWidth) / 2.0;
        y = geo.top() + (geo.height() - badgeHeight) / 2.0;
        break;
    case 5: // Right
        x = geo.right() - margin - badgeWidth;
        y = geo.top() + (geo.height() - badgeHeight) / 2.0;
        break;
    case 6: // Bottom-Left
        x = geo.left() + margin;
        y = geo.bottom() - margin - badgeHeight;
        break;
    case 7: // Bottom
        x = geo.left() + (geo.width() - badgeWidth) / 2.0;
        y = geo.bottom() - margin - badgeHeight;
        break;
    case 8: // Bottom-Right
        x = geo.right() - margin - badgeWidth;
        y = geo.bottom() - margin - badgeHeight;
        break;
    default:
        x = geo.left() + margin;
        y = geo.top() + margin;
        break;
    }

    if (geo.width() >= badgeWidth) {
        x = std::max(geo.left(), std::min(x, geo.right() - badgeWidth));
    }
    if (geo.height() >= badgeHeight) {
        y = std::max(geo.top(), std::min(y, geo.bottom() - badgeHeight));
    }

    return QRectF(x, y, badgeWidth, badgeHeight);
}

inline QRectF computeTopBarPinnedBadgeRect(const QRectF &frameGeo, const QRectF &clientGeo, bool hasDec,
                                          qreal badgeW, qreal badgeH, int altIndex = 0)
{
    const bool validDec = hasDec && (clientGeo.top() > frameGeo.top() + 4.0);
    const qreal titlebarH = validDec ? (clientGeo.top() - frameGeo.top()) : 32.0;
    const qreal badgeY = frameGeo.top() + std::max<qreal>(2.0, (titlebarH - badgeH) / 2.0);

    qreal badgeX = frameGeo.left();

    switch (altIndex) {
    case 0: { // Primary: Right side of top bar, before window control buttons (minimize, maximize, close)
        const qreal rightOffset = validDec ? 115.0 : 55.0;
        badgeX = frameGeo.right() - rightOffset - badgeW;
        if (badgeX < frameGeo.left() + 40.0) {
            badgeX = std::max<qreal>(frameGeo.left() + 8.0, frameGeo.right() - badgeW - 8.0);
        }
        break;
    }
    case 1: { // Alt 1: Left side of top bar, next to window icon / menu
        badgeX = frameGeo.left() + (validDec ? 34.0 : 12.0);
        break;
    }
    case 2: { // Alt 2: Far right corner of top bar
        badgeX = frameGeo.right() - 8.0 - badgeW;
        break;
    }
    case 3: // Alt 3: Center of top bar
    default: {
        badgeX = frameGeo.left() + (frameGeo.width() - badgeW) / 2.0;
        break;
    }
    }

    if (frameGeo.width() >= badgeW) {
        badgeX = std::max(frameGeo.left() + 4.0, std::min(badgeX, frameGeo.right() - badgeW - 4.0));
    }
    return QRectF(badgeX, badgeY, badgeW, badgeH);
}

inline bool isBadgeRectOccluded(const QRectF &badgeRect,
                                const QList<QRectF> &occludingWindowRects,
                                const QList<QRectF> &hudCollisionRects,
                                const QRectF &screenBounds = QRectF())
{
    if (!screenBounds.isEmpty() && !screenBounds.intersects(badgeRect)) {
        return true;
    }
    for (const QRectF &hudRect : hudCollisionRects) {
        if (hudRect.intersects(badgeRect)) {
            return true;
        }
    }
    for (const QRectF &winRect : occludingWindowRects) {
        if (winRect.intersects(badgeRect)) {
            return true;
        }
    }
    return false;
}

inline QRectF findBestBadgePosition(const QRectF &visibleWindowGeo,
                                   int defaultPosition,
                                   qreal badgeW,
                                   qreal badgeH,
                                   qreal margin,
                                   const QRectF &screenRect,
                                   const QList<QRectF> &occludingWindowRects,
                                   const QList<QRectF> &hudCollisionRects,
                                   bool *outFoundVisible = nullptr)
{
    auto clampRect = [](QRectF r, const QRectF &sRect) -> QRectF {
        if (sRect.isValid() && !sRect.isEmpty()) {
            if (r.left() < sRect.left() + 4.0) r.moveLeft(sRect.left() + 4.0);
            if (r.right() > sRect.right() - 4.0) r.moveRight(sRect.right() - 4.0);
            if (r.top() < sRect.top() + 4.0) r.moveTop(sRect.top() + 4.0);
            if (r.bottom() > sRect.bottom() - 4.0) r.moveBottom(sRect.bottom() - 4.0);
        }
        return r;
    };

    QRectF badgeRect = clampRect(computeBadgeRect(visibleWindowGeo, defaultPosition, badgeW, badgeH, margin), screenRect);

    if (!isBadgeRectOccluded(badgeRect, occludingWindowRects, hudCollisionRects, screenRect)) {
        if (outFoundVisible) {
            *outFoundVisible = true;
        }
        return badgeRect;
    }

    // Choose alternative search order based on the default position family
    QList<int> altOrder;
    if (defaultPosition == 7 || defaultPosition == 6 || defaultPosition == 8) {
        // Bottom family: prefer other bottom positions, then sides, then center, then top
        altOrder = { 7, 6, 8, 3, 5, 4, 1, 0, 2 };
    } else if (defaultPosition == 1 || defaultPosition == 0 || defaultPosition == 2) {
        // Top family: prefer other top positions, then sides, then center, then bottom
        altOrder = { 1, 0, 2, 3, 5, 4, 7, 6, 8 };
    } else {
        // Middle / Center: prefer top, then bottom, then sides, then center
        altOrder = { 4, 1, 7, 3, 5, 0, 2, 6, 8 };
    }

    for (int altPos : altOrder) {
        if (altPos == defaultPosition) continue;
        QRectF altRect = clampRect(computeBadgeRect(visibleWindowGeo, altPos, badgeW, badgeH, margin), screenRect);

        if (!isBadgeRectOccluded(altRect, occludingWindowRects, hudCollisionRects, screenRect)) {
            if (outFoundVisible) {
                *outFoundVisible = true;
            }
            return altRect;
        }
    }

    // 3. Aggressive unoccluded visible region search:
    // When the 9 standard points are obstructed, compute the exact unoccluded visible region
    // of the window and place the badge inside the largest available unoccluded rectangle.
    QRegion unoccluded(visibleWindowGeo.toAlignedRect());
    for (const QRectF &ow : occludingWindowRects) {
        if (ow.isValid() && !ow.isEmpty()) {
            unoccluded -= ow.toAlignedRect();
        }
    }
    for (const QRectF &hr : hudCollisionRects) {
        if (hr.isValid() && !hr.isEmpty()) {
            unoccluded -= hr.toAlignedRect();
        }
    }

    // A) Search for largest unoccluded rectangle that can contain the badge
    QRect bestSubRect;
    int maxArea = 0;
    for (const QRect &r : unoccluded) {
        if (r.width() >= badgeW && r.height() >= badgeH) {
            int area = r.width() * r.height();
            if (area > maxArea) {
                maxArea = area;
                bestSubRect = r;
            }
        }
    }
    if (!bestSubRect.isEmpty()) {
        qreal bx = bestSubRect.center().x() - (badgeW / 2.0);
        qreal by = bestSubRect.center().y() - (badgeH / 2.0);
        QRectF candidateRect = clampRect(QRectF(bx, by, badgeW, badgeH), screenRect);
        if (!isBadgeRectOccluded(candidateRect, occludingWindowRects, hudCollisionRects, screenRect)) {
            if (outFoundVisible) *outFoundVisible = true;
            return candidateRect;
        }
    }

    // B) Sample 5 anchor points in all visible rectangles that are at least 80% of badge dimensions
    for (const QRect &r : unoccluded) {
        if (r.width() >= badgeW * 0.8 && r.height() >= badgeH * 0.8) {
            const QPoint anchors[] = {
                r.center(),
                QPoint(r.left() + qRound(badgeW / 2.0) + 2, r.top() + qRound(badgeH / 2.0) + 2),
                QPoint(r.right() - qRound(badgeW / 2.0) - 2, r.top() + qRound(badgeH / 2.0) + 2),
                QPoint(r.left() + qRound(badgeW / 2.0) + 2, r.bottom() - qRound(badgeH / 2.0) - 2),
                QPoint(r.right() - qRound(badgeW / 2.0) - 2, r.bottom() - qRound(badgeH / 2.0) - 2)
            };
            for (const QPoint &pt : anchors) {
                QRectF testRect(pt.x() - badgeW / 2.0, pt.y() - badgeH / 2.0, badgeW, badgeH);
                testRect = clampRect(testRect, screenRect);
                if (!isBadgeRectOccluded(testRect, occludingWindowRects, hudCollisionRects, screenRect)) {
                    if (outFoundVisible) *outFoundVisible = true;
                    return testRect;
                }
            }
        }
    }

    // C) Check center of the overall bounding rect of unoccluded visible region
    const QRect unoccludedBounds = unoccluded.boundingRect();
    if (!unoccludedBounds.isEmpty() && (unoccludedBounds.width() >= badgeW || unoccludedBounds.height() >= badgeH)) {
        qreal bx = qBound(screenRect.left() + 4.0, (qreal)unoccludedBounds.center().x() - (badgeW / 2.0), screenRect.right() - badgeW - 4.0);
        qreal by = qBound(screenRect.top() + 4.0, (qreal)unoccludedBounds.center().y() - (badgeH / 2.0), screenRect.bottom() - badgeH - 4.0);
        QRectF candidateRect(bx, by, badgeW, badgeH);
        if (candidateRect.intersects(visibleWindowGeo) && !isBadgeRectOccluded(candidateRect, occludingWindowRects, hudCollisionRects, screenRect)) {
            if (outFoundVisible) *outFoundVisible = true;
            return candidateRect;
        }
    }

    // D) Fallback if substantial visible area remains (HUD is absolute last resort)
    if (!unoccluded.isEmpty()) {
        int totalVisibleArea = 0;
        for (const QRect &r : unoccluded) {
            totalVisibleArea += r.width() * r.height();
        }
        if (totalVisibleArea >= badgeW * badgeH * 1.2) {
            QRect bestR;
            int maxA = 0;
            for (const QRect &r : unoccluded) {
                if (r.width() * r.height() > maxA) {
                    maxA = r.width() * r.height();
                    bestR = r;
                }
            }
            if (!bestR.isEmpty()) {
                qreal bx = bestR.center().x() - (badgeW / 2.0);
                qreal by = bestR.center().y() - (badgeH / 2.0);
                QRectF candidateRect = clampRect(QRectF(bx, by, badgeW, badgeH), screenRect);
                if (outFoundVisible) *outFoundVisible = true;
                return candidateRect;
            }
        }
    }

    if (outFoundVisible) {
        *outFoundVisible = false;
    }
    return badgeRect;
}

inline QPointF computeCursorWarpPos(int warpMode, const QRectF &frameGeo, const QRectF &clientGeo, bool hasDec = false)
{
    if (warpMode <= 0 || frameGeo.isEmpty()) {
        return QPointF();
    }
    if (warpMode == 1) { // Center of Window
        if (hasDec && !clientGeo.isEmpty()) {
            return clientGeo.center();
        }
        return frameGeo.center();
    }
    if (warpMode == 2) { // Top-Left / Titlebar
        if (hasDec && !clientGeo.isEmpty() && clientGeo.top() > frameGeo.top()) {
            const qreal titlebarH = clientGeo.top() - frameGeo.top();
            const qreal warpX = qBound(frameGeo.left() + 5.0, frameGeo.left() + 30.0, frameGeo.right() - 5.0);
            const qreal warpY = frameGeo.top() + (titlebarH / 2.0);
            return QPointF(warpX, warpY);
        }
        const qreal warpX = qBound(frameGeo.left() + 5.0, frameGeo.left() + 25.0, frameGeo.right() - 5.0);
        const qreal warpY = qBound(frameGeo.top() + 5.0, frameGeo.top() + 25.0, frameGeo.bottom() - 5.0);
        return QPointF(warpX, warpY);
    }
    return QPointF();
}

inline qreal computeBadgeWidth(qreal baseHeight, const QString &customLabel = QString(),
                               bool showIcon = false, bool showThumbnail = false,
                               qreal thumbnailAspect = 1.6, int iconSize = 0,
                               int thumbWidth = 0, int labelFontSize = 0,
                               const QString &labelFontFamily = QString(),
                               int thumbHeight = 0,
                               const QString &recentKey = QString(),
                               int letterFontSize = 0,
                               const QString &letterFontFamily = QString(),
                               bool hasLetter = true,
                               bool isPlayingAudio = false,
                               const QString &badgeShape = QString())
{
    const QString cleanLabel = customLabel.trimmed();
    if (!hasLetter && cleanLabel == QStringLiteral("●") && !isPlayingAudio) {
        return baseHeight;
    }

    const qreal baseW = hasLetter ? qRound(baseHeight * 1.35) : 0.0;
    qreal totalW = baseW;

    if (isPlayingAudio) {
        totalW += qRound(baseHeight * 0.95);
    }

    if (!recentKey.trimmed().isEmpty()) {
        const QString rKey = recentKey.trimmed();
        const QString fam = letterFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : letterFontFamily.trimmed();
        QFont rFont(fam);
        rFont.setBold(true);
        const int lPx = (letterFontSize > 0) ? letterFontSize : qMax(8, qRound(baseHeight * 0.52));
        rFont.setPixelSize(qMax(8, qRound(lPx * 0.82)));
        QFontMetrics fm(rFont);
        totalW += fm.horizontalAdvance(rKey) + 12.0;
    }

    if (showIcon) {
        const int maxIconDim = qMax(12, qRound(baseHeight - 6.0));
        const int iconDim = (iconSize > 0) ? qMin(iconSize, maxIconDim) : qRound(baseHeight * 0.70);
        totalW += iconDim + 10.0;
    }

    if (showThumbnail) {
        const qreal maxThumbH = qMax(12.0, baseHeight - 6.0);
        const qreal effThumbH = (thumbHeight > 0) ? qMin(qreal(thumbHeight), maxThumbH) : maxThumbH;
        const qreal configAspect = (thumbHeight > 0 && thumbWidth > 0) ? (qreal(thumbWidth) / qreal(thumbHeight)) : thumbnailAspect;
        const qreal aspect = qBound(1.0, configAspect, 2.0);
        const qreal effThumbW = (thumbWidth > 0) ? qMin(qreal(thumbWidth), qreal(qRound(effThumbH * aspect))) : qreal(qRound(effThumbH * aspect));
        totalW += effThumbW + 10.0;
    }

    if (badgeShape == QStringLiteral("pill") && (showThumbnail || showIcon || !cleanLabel.isEmpty() || isPlayingAudio)) {
        totalW += qRound(baseHeight * 0.35);
    }

    if (cleanLabel.isEmpty()) {
        return totalW;
    }

    if (cleanLabel.startsWith(QStringLiteral("●"))) {
        const qreal dotR = qMax(5.0, (baseHeight - 4.0) * 0.32);
        const qreal dotSectionW = (dotR + 2.8) * 2.0 + 12.0;
        const QString restLabel = cleanLabel.mid(1).trimmed();
        if (restLabel.isEmpty()) {
            return totalW + dotSectionW;
        }

        const QString family = labelFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : labelFontFamily.trimmed();
        QFont labelFont(family);
        labelFont.setPixelSize((labelFontSize > 0) ? labelFontSize : qMax(8, qRound(baseHeight * 0.44)));
        labelFont.setBold(true);
        QFontMetrics fm(labelFont);

        QString displayRest = restLabel;
        const int maxLabelW = 160;
        if (fm.horizontalAdvance(displayRest) > maxLabelW) {
            displayRest = fm.elidedText(displayRest, Qt::ElideRight, maxLabelW);
        }
        return totalW + dotSectionW + fm.horizontalAdvance(displayRest) + 6.0;
    }

    const QString family = labelFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : labelFontFamily.trimmed();
    QFont labelFont(family);
    labelFont.setPixelSize((labelFontSize > 0) ? labelFontSize : qMax(8, qRound(baseHeight * 0.44)));
    labelFont.setBold(true);
    QFontMetrics fm(labelFont);

    QString displayLabel = cleanLabel;
    const int maxLabelW = 160;
    if (fm.horizontalAdvance(displayLabel) > maxLabelW) {
        displayLabel = fm.elidedText(displayLabel, Qt::ElideRight, maxLabelW);
    }

    const int labelW = fm.horizontalAdvance(displayLabel);
    return totalW + labelW + 18.0;
}

inline qreal computeBadgeWidth(const BadgeConfig &cfg, qreal baseHeight, const QString &customLabel = QString(), const QString &recentKey = QString(), bool hasLetter = true, bool isPlayingAudio = false)
{
    const bool showI = hasLetter && (cfg.windowShowIcon || cfg.showIcon);
    const bool showT = hasLetter && (cfg.windowShowThumbnail || cfg.showThumbnail);
    const int iconSz = (cfg.windowIconSize > 0) ? cfg.windowIconSize : cfg.iconSize;
    const int thumbW = (cfg.windowThumbnailWidth > 0) ? cfg.windowThumbnailWidth : cfg.thumbnailWidth;
    const int thumbH = (cfg.windowThumbnailHeight > 0) ? cfg.windowThumbnailHeight : cfg.thumbnailHeight;
    const int labelSz = (cfg.windowLabelFontSize > 0) ? cfg.windowLabelFontSize : cfg.labelFontSize;
    const int letterSz = (cfg.windowLetterFontSize > 0) ? cfg.windowLetterFontSize : cfg.letterFontSize;
    const QString &shape = cfg.activeTheme.windowBadge.shape;
    const qreal audioScale = qBound(0.7, cfg.activeTheme.windowBadge.audioIndicatorScale > 0.0 ? cfg.activeTheme.windowBadge.audioIndicatorScale : 1.0, 3.0);
    qreal w = computeBadgeWidth(baseHeight, customLabel, showI, showT,
                             1.6, iconSz, thumbW, labelSz, cfg.labelFontFamily,
                             thumbH, recentKey, letterSz, cfg.letterFontFamily, hasLetter, false, shape);
    if (isPlayingAudio) {
        w += qRound(baseHeight * 0.95 * audioScale);
    }
    return w;
}

inline void drawHighContrastPinDot(QPainter &p, const QPointF &center, qreal radius, qreal scale, const QColor &customCore = QColor())
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal r = radius;

    // 1. Soft elevation drop shadow for depth
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 160));
    p.drawEllipse(center + QPointF(0, 1.2 * scale), r + 2.0 * scale, r + 2.0 * scale);

    // 2. Outer luminous halo/ring (guarantees clear distinction on pitch-black / dark backgrounds)
    p.setBrush(QColor(255, 255, 255, 220));
    p.drawEllipse(center, r + 2.5 * scale, r + 2.5 * scale);

    // 3. Thick obsidian-black perimeter ring (guarantees high contrast > 15:1 against light/white backgrounds)
    p.setBrush(QColor(10, 12, 16, 255));
    p.drawEllipse(center, r + 1.5 * scale, r + 1.5 * scale);

    // 4. Vibrant jewel-like core with radial gradient
    const QColor baseCore = customCore.isValid() ? customCore : QColor(255, 185, 0); // Vivid Amber Gold
    QRadialGradient grad(center - QPointF(r * 0.25, r * 0.25), r * 1.25);
    grad.setColorAt(0.0, QColor(255, 225, 90));
    grad.setColorAt(0.6, baseCore);
    grad.setColorAt(1.0, baseCore.darker(130));
    p.setBrush(grad);
    p.drawEllipse(center, r, r);

    // 5. Specular highlight pip for crisp luminance
    p.setBrush(QColor(255, 255, 255, 240));
    p.drawEllipse(center - QPointF(r * 0.30, r * 0.30), r * 0.35, r * 0.35);

    p.restore();
}

inline QImage renderPinDotBadgeImage(qreal baseSize, qreal scale, const QColor &coreColor = QColor())
{
    const int w = qMax(1, qRound(baseSize * scale));
    const int h = w;

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QPointF center(w / 2.0, h / 2.0);
    const qreal r = qMax(4.0 * scale, (w / 2.0) - 3.5 * scale);

    drawHighContrastPinDot(p, center, r, scale, coreColor);

    p.end();
    return img;
}

inline void drawAudioSpeaker(QPainter &p, const QRectF &rect, const QColor &color = QColor(241, 196, 15), const QColor &bgColor = QColor())
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    const QColor effColor = bgColor.isValid() ? dynamicAudioSpeakerColor(bgColor, color) : color;

    const qreal w = rect.width();
    const qreal h = rect.height();
    const qreal x = rect.x();
    const qreal y = rect.y();

    // Speaker body: box + cone
    QPainterPath body;
    const qreal boxW = w * 0.26;
    const qreal boxH = h * 0.44;
    const qreal boxX = x + w * 0.04;
    const qreal boxY = y + (h - boxH) / 2.0;
    body.addRect(boxX, boxY, boxW, boxH);

    const qreal coneX = boxX + boxW;
    const qreal coneMouthX = x + w * 0.52;
    const qreal coneTopY = y + h * 0.14;
    const qreal coneBottomY = y + h * 0.86;

    QPolygonF conePoly;
    conePoly << QPointF(coneX, boxY)
             << QPointF(coneMouthX, coneTopY)
             << QPointF(coneMouthX, coneBottomY)
             << QPointF(coneX, boxY + boxH);
    body.addPolygon(conePoly);

    // Subtle halo backing for crisp definition on light, yellow, or patterned surfaces
    const bool isLightEffColor = (perceivedLuminance(effColor) > 0.45);
    const QColor haloColor = isLightEffColor ? QColor(0, 0, 0, 95) : QColor(255, 255, 255, 80);

    const QRectF innerWaveRect(x + w * 0.36, y + h * 0.22, w * 0.32, h * 0.56);
    const QRectF outerWaveRect(x + w * 0.44, y + h * 0.10, w * 0.44, h * 0.80);
    const qreal wavePenWidth = qMax(1.5, w * 0.09);

    // Halo pass
    p.setBrush(Qt::NoBrush);
    QPen haloPen(haloColor, wavePenWidth + 1.2);
    haloPen.setCapStyle(Qt::RoundCap);
    p.setPen(haloPen);
    p.drawArc(innerWaveRect, -45 * 16, 90 * 16);
    p.drawArc(outerWaveRect, -48 * 16, 96 * 16);

    p.setPen(QPen(haloColor, 0.8));
    p.setBrush(effColor);
    p.drawPath(body.simplified());

    // Foreground sound waves (arcs) on the right
    p.setBrush(Qt::NoBrush);
    QPen wavePen(effColor, wavePenWidth);
    wavePen.setCapStyle(Qt::RoundCap);
    p.setPen(wavePen);

    // Inner wave
    p.drawArc(innerWaveRect, -45 * 16, 90 * 16);

    // Outer wave
    p.drawArc(outerWaveRect, -48 * 16, 96 * 16);

    p.restore();
}

inline void drawAudioIndicator(QPainter &p, const QRectF &rect, const QString &style = QStringLiteral("speaker_icon"), const QColor &color = QColor(241, 196, 15), const QColor &bgColor = QColor())
{
    if (style == QStringLiteral("soundwave_pulse")) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, true);
        const QColor effColor = bgColor.isValid() ? dynamicAudioSpeakerColor(bgColor, color) : color;
        const bool isLightEffColor = (perceivedLuminance(effColor) > 0.45);
        const QColor haloColor = isLightEffColor ? QColor(0, 0, 0, 95) : QColor(255, 255, 255, 80);

        const qreal w = rect.width();
        const qreal h = rect.height();
        const qreal x = rect.x();
        const qreal y = rect.y();

        const int numBars = 3;
        const qreal barW = qMax(2.0, w * 0.20);
        const qreal gap = (w - numBars * barW) / qreal(numBars - 1);
        const qreal barHeights[3] = { h * 0.55, h * 0.95, h * 0.70 };

        for (int i = 0; i < numBars; ++i) {
            const qreal bx = x + i * (barW + gap);
            const qreal bh = barHeights[i];
            const qreal by = y + (h - bh) / 2.0;
            const QRectF bRect(bx, by, barW, bh);
            const qreal br = barW / 2.0;

            p.setPen(QPen(haloColor, 1.2));
            p.setBrush(effColor);
            p.drawRoundedRect(bRect, br, br);
        }
        p.restore();
    } else if (style == QStringLiteral("minimal_dot")) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, true);
        const QColor effColor = bgColor.isValid() ? dynamicAudioSpeakerColor(bgColor, color) : color;
        const bool isLightEffColor = (perceivedLuminance(effColor) > 0.45);
        const QColor haloColor = isLightEffColor ? QColor(0, 0, 0, 95) : QColor(255, 255, 255, 80);

        const qreal w = rect.width();
        const qreal h = rect.height();
        const QPointF center(rect.x() + w / 2.0, rect.y() + h / 2.0);
        const qreal coreR = qMax(2.5, qMin(w, h) * 0.22);
        const qreal ringR = qMax(4.5, qMin(w, h) * 0.42);

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(haloColor, 2.0));
        p.drawEllipse(center, ringR, ringR);
        p.setPen(QPen(effColor, 1.4));
        p.drawEllipse(center, ringR, ringR);

        p.setPen(QPen(haloColor, 0.8));
        p.setBrush(effColor);
        p.drawEllipse(center, coreR, coreR);
        p.restore();
    } else {
        drawAudioSpeaker(p, rect, color, bgColor);
    }
}

inline QImage renderBadgeImage(const BadgeConfig &cfg,
                               const QChar &letter,
                               const QColor &bgColor,
                               const QColor &textColor = QColor(),
                               bool isJumpMode = false,
                               int baseSize = 0,
                               qreal scale = 1.0,
                               const QString &customLabel = QString(),
                               const QIcon &icon = QIcon(),
                               const QImage &thumbnail = QImage(),
                               const QString &recentKey = QString(),
                               bool isRecent = false,
                               bool isStashed = false,
                               bool isPlayingAudio = false)
{
    Q_UNUSED(isRecent);
    const int effectiveBaseHeight = (baseSize > 0)
        ? baseSize
        : (isJumpMode ? cfg.jumpBadgeSize : cfg.windowBadgeSize);

    const QString cleanRecentKey = recentKey.trimmed();
    const bool hasRecentKey = !cleanRecentKey.isEmpty();

    const QString cleanLabel = customLabel.trimmed();
    const bool hasLabel = !cleanLabel.isEmpty();

    const bool hasIcon = (cfg.windowShowIcon || cfg.showIcon) && !icon.isNull();
    const int effectiveIconSize = (cfg.windowIconSize > 0) ? cfg.windowIconSize : cfg.iconSize;
    const int maxIconDim = qMax(12, effectiveBaseHeight - 6);
    const int iconDim = hasIcon
        ? ((effectiveIconSize > 0) ? qMin(effectiveIconSize, maxIconDim) : qRound(effectiveBaseHeight * 0.70))
        : 0;
    const int iconSectionW = hasIcon ? (iconDim + 10) : 0;

    const bool hasThumb = (cfg.windowShowThumbnail || cfg.showThumbnail) && !thumbnail.isNull();

    const bool hasLetter = !letter.isNull();
    if (!hasLetter && cleanLabel == QStringLiteral("●")) {
        return renderPinDotBadgeImage(effectiveBaseHeight, scale, bgColor);
    }
    const int effWinThumbSize = (cfg.windowThumbnailSize > 0) ? cfg.windowThumbnailSize : cfg.thumbnailSize;
    const int maxThumbW = (cfg.windowThumbnailWidth > 0) ? cfg.windowThumbnailWidth : ((effWinThumbSize > 0) ? effWinThumbSize : cfg.thumbnailWidth);
    const int maxThumbH = (cfg.windowThumbnailHeight > 0) ? cfg.windowThumbnailHeight : ((effWinThumbSize > 0) ? effWinThumbSize : cfg.thumbnailHeight);
    const int maxPillThumbH = qMax(12, effectiveBaseHeight - 6);
    int thumbW = 0;
    int thumbH = 0;
    if (hasThumb) {
        if (thumbnail.width() > 0 && thumbnail.height() > 0) {
            const int targetMaxH = (maxThumbH > 0) ? qMin(maxThumbH, maxPillThumbH) : maxPillThumbH;
            const QSize maxBox(maxThumbW, targetMaxH);
            const QSize fitSize = thumbnail.size().scaled(maxBox, Qt::KeepAspectRatio);
            thumbW = qMax(10, fitSize.width());
            thumbH = qMax(10, fitSize.height());
        } else {
            thumbH = (maxThumbH > 0) ? qMin(maxThumbH, maxPillThumbH) : maxPillThumbH;
            thumbW = (maxThumbW > 0) ? maxThumbW : qRound(thumbH * 1.6);
        }
    }
    const int thumbSectionW = hasThumb ? (thumbW + 10) : 0;

    const QString labelFam = cfg.labelFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.labelFontFamily.trimmed();
    QFont labelFont(labelFam);
    const int effectiveLabelFontSize = (cfg.windowLabelFontSize > 0) ? cfg.windowLabelFontSize : cfg.labelFontSize;
    const int labelPx = (effectiveLabelFontSize > 0) ? qRound(effectiveLabelFontSize * scale) : qMax(8, qRound(effectiveBaseHeight * 0.44 * scale));
    labelFont.setPixelSize(labelPx);
    labelFont.setBold(true);
    QFontMetrics fmLabel(labelFont);

    QString displayLabel = cleanLabel;
    int labelTextWidth = 0;
    int labelSectionW = 0;
    if (hasLabel) {
        if (cleanLabel.startsWith(QStringLiteral("●"))) {
            const qreal unscaledDotR = qMax(5.0, (effectiveBaseHeight - 4.0) * 0.32);
            const qreal dotSectionW = (unscaledDotR + 2.8) * 2.0 + 12.0;
            const QString restLabel = cleanLabel.mid(1).trimmed();
            if (restLabel.isEmpty()) {
                labelSectionW = qRound(dotSectionW);
            } else {
                const int maxLabelW = qRound(160 * scale);
                QString displayRest = restLabel;
                if (fmLabel.horizontalAdvance(displayRest) > maxLabelW) {
                    displayRest = fmLabel.elidedText(displayRest, Qt::ElideRight, maxLabelW);
                }
                labelSectionW = qRound(dotSectionW + (fmLabel.horizontalAdvance(displayRest) / scale) + 6.0);
            }
        } else {
            const int maxLabelW = qRound(160 * scale);
            if (fmLabel.horizontalAdvance(displayLabel) > maxLabelW) {
                displayLabel = fmLabel.elidedText(displayLabel, Qt::ElideRight, maxLabelW);
            }
            labelTextWidth = fmLabel.horizontalAdvance(displayLabel);
            labelSectionW = qRound((labelTextWidth + 18 * scale) / scale);
        }
    }

    const QString letterFam = cfg.letterFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.letterFontFamily.trimmed();
    QFont font(letterFam);
    font.setBold(true);
    const int effectiveLetterFontSize = (cfg.windowLetterFontSize > 0) ? cfg.windowLetterFontSize : cfg.letterFontSize;
    const int letterPx = (effectiveLetterFontSize > 0) ? qRound(effectiveLetterFontSize * scale) : qMax(8, qRound(effectiveBaseHeight * 0.52 * scale));
    font.setPixelSize(letterPx);

    QFont rFont(letterFam);
    int rTextW = 0;
    int recentSectionW = 0;
    if (hasRecentKey) {
        rFont.setBold(true);
        rFont.setPixelSize(qMax(8, qRound(letterPx * 0.82)));
        QFontMetrics fmR(rFont);
        rTextW = fmR.horizontalAdvance(cleanRecentKey);
        recentSectionW = qRound((rTextW + 12.0 * scale) / scale);
    }

    const qreal audioScale = qBound(0.7, cfg.activeTheme.windowBadge.audioIndicatorScale > 0.0 ? cfg.activeTheme.windowBadge.audioIndicatorScale : 1.0, 3.0);
    const int audioSectionW = isPlayingAudio ? qRound(effectiveBaseHeight * 0.95 * audioScale) : 0;
    const int effectiveLetterWidth = hasLetter ? qRound(effectiveBaseHeight * 1.35) : 0;
    const QString &badgeShape = cfg.activeTheme.windowBadge.shape;
    const int endCapPadding = (badgeShape == QStringLiteral("pill") && (hasThumb || hasIcon || hasLabel || isPlayingAudio))
        ? qRound(effectiveBaseHeight * 0.35)
        : 0;
    const int effectiveBaseWidth = effectiveLetterWidth + recentSectionW + iconSectionW + thumbSectionW + labelSectionW + audioSectionW + endCapPadding;

    const int w = qMax(1, qRound(effectiveBaseWidth * scale));
    const int h = qMax(1, qRound(effectiveBaseHeight * scale));

    QImage img(w, h, QImage::Format_RGBA8888_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal margin = 2.0 * scale;
    const QRectF rect(margin, margin, w - 2 * margin, h - 2 * margin);
    const int badgeChamfer = cfg.activeTheme.resolveInt(QString::number(cfg.activeTheme.windowBadge.chamferSize), 5);
    const qreal radius = (badgeShape == QStringLiteral("sharp"))
        ? 0.0
        : ((cfg.activeTheme.windowBadge.cornerRadius > 0)
            ? (cfg.activeTheme.windowBadge.cornerRadius * scale)
            : ((cfg.cornerRadius == 0) ? 0.0 : qMax(1.0, cfg.cornerRadius * scale)));

    // Drop shadow (rendered outside the pill so translucent pills remain vibrant)
    QPainterPath pillPath;
    addThemedShapePath(pillPath, rect, badgeShape, radius, badgeChamfer * scale);
    QPainterPath shadowPath;
    addThemedShapePath(shadowPath, rect.translated(0, 2.0 * scale), badgeShape, radius, badgeChamfer * scale);
    p.setPen(Qt::NoPen);
    p.fillPath(shadowPath.subtracted(pillPath), QColor(0, 0, 0, isJumpMode ? 150 : 100));

    // Background color with opacity
    const QColor themeBgNormal = cfg.activeTheme.resolveColor(cfg.activeTheme.windowBadge.bgNormal, cfg.activeTheme.resolveColor(QStringLiteral("$bgCard"), cfg.defaultBgColor));
    const double themeOpacity = (cfg.activeTheme.hudContainer.bgOpacity > 0.05) ? cfg.activeTheme.hudContainer.bgOpacity : (cfg.opacityPercent / 100.0);
    const bool isCustomMarkColor = (bgColor.isValid() && bgColor.rgb() != cfg.defaultBgColor.rgb() && bgColor.rgb() != QColor(35, 38, 41).rgb());
    QColor effectiveBg = isCustomMarkColor ? bgColor : (isStashed ? QColor(18, 42, 28) : themeBgNormal);
    if (isStashed) {
        if (isCustomMarkColor) {
            int h, s, v, a;
            effectiveBg.getHsv(&h, &s, &v, &a);
            effectiveBg = QColor::fromHsv(h, qRound(s * 0.70), qRound(v * 0.90), a);
        }
        effectiveBg.setAlphaF(qBound(0.1, effectiveBg.alphaF() * themeOpacity * 0.95, 1.0));
    } else {
        effectiveBg.setAlphaF(qBound(0.1, effectiveBg.alphaF() * themeOpacity, 1.0));
    }

    // Contrasting text color & border
    const QColor autoTextColor = contrastingTextColor(effectiveBg);
    const QColor effectiveTextColor = textColor.isValid() ? textColor : autoTextColor;
    const bool isLightBg = (effectiveTextColor == Qt::black) || (perceivedLuminance(effectiveBg) > 0.53);

    // Background pill
    p.setBrush(effectiveBg);
    QColor borderColor;
    if (isStashed) {
        borderColor = isCustomMarkColor ? bgColor : QColor(46, 204, 113, 245);
    } else {
        const QColor themeBorder = cfg.activeTheme.resolveColor(cfg.activeTheme.windowBadge.borderColor);
        if (themeBorder.isValid()) {
            borderColor = isJumpMode ? cfg.activeTheme.resolveColor(QStringLiteral("$accentColor"), themeBorder) : themeBorder;
        } else if (isLightBg) {
            borderColor = isJumpMode ? QColor(0, 0, 0, 180) : QColor(0, 0, 0, 120);
        } else {
            if (!cfg.letterColorAuto && cfg.letterColor.isValid() && contrastRatio(effectiveBg, cfg.letterColor) >= 2.5) {
                borderColor = QColor(cfg.letterColor.red(), cfg.letterColor.green(), cfg.letterColor.blue(), isJumpMode ? 220 : 160);
            } else {
                borderColor = isJumpMode ? QColor(255, 255, 255, 230) : QColor(255, 255, 255, 170);
            }
        }
    }
    QPen borderPen(borderColor, (isStashed ? (isJumpMode ? 2.4 : 1.8) : (isJumpMode ? 2.0 : 1.2)) * scale);
    if (isStashed) {
        borderPen.setStyle(Qt::CustomDashLine);
        borderPen.setDashPattern({5, 3});
    }
    p.setPen(borderPen);
    drawThemedShape(p, rect, badgeShape, radius, badgeChamfer * scale);

    const QColor sepCol = isLightBg ? QColor(0, 0, 0, 70) : QColor(255, 255, 255, 90);

    p.setFont(font);
    QColor effLetterColor = autoTextColor;
    const QColor themeTextPrimary = cfg.activeTheme.resolveColor(QStringLiteral("$textPrimary"), autoTextColor);
    if (!isCustomMarkColor && cfg.fixedLetterColors && letter.isLetter()) {
        const QColor fixedCol = LeapKKeyboardOverlay::colorForLetter(letter);
        if (contrastRatio(effectiveBg, fixedCol) >= 2.5) {
            effLetterColor = fixedCol;
        } else {
            effLetterColor = autoTextColor;
        }
    } else if (!cfg.letterColorAuto && cfg.letterColor.isValid()) {
        if (contrastRatio(effectiveBg, cfg.letterColor) >= 2.5) {
            effLetterColor = cfg.letterColor;
        } else {
            // Background color does not provide sufficient contrast for the configured letter color
            // (e.g. amber letters on an amber recent/marked badge, or white on light badge).
            // Fall back to auto-contrast text color to prevent unreadable badges.
            effLetterColor = autoTextColor;
        }
    } else if (contrastRatio(effectiveBg, themeTextPrimary) >= 3.0) {
        effLetterColor = themeTextPrimary;
    }
    p.setPen(effLetterColor);

    p.save();
    p.setClipPath(pillPath);

    const bool hasExtra = hasIcon || hasThumb || hasLabel || hasRecentKey || isPlayingAudio;
    if (!hasExtra) {
        p.drawText(rect, Qt::AlignCenter, QString(letter.toUpper()));
    } else {
        qreal currentX = margin;

        // 1. Letter & optional recent key
        if (hasLetter) {
            const qreal letterW = qRound(effectiveLetterWidth * scale);
            const QRectF letterRect(currentX, margin, letterW - margin, h - 2 * margin);
            p.drawText(letterRect, Qt::AlignCenter, QString(letter.toUpper()));
            currentX += letterW;
        }

        if (hasRecentKey) {
            const qreal sepRecentX = currentX - 1.0 * scale;
            p.setPen(QPen(sepCol, 1.2 * scale));
            p.drawLine(QPointF(sepRecentX, margin + 4.0 * scale), QPointF(sepRecentX, h - margin - 4.0 * scale));

            const qreal recentAreaW = recentSectionW * scale;
            const QRectF recentRect(sepRecentX, margin, recentAreaW, h - 2 * margin);
            p.setFont(rFont);
            p.setPen(effLetterColor);
            p.drawText(recentRect, Qt::AlignCenter, cleanRecentKey);

            p.setFont(font);
            currentX += recentAreaW;
        }

        // 2. Icon
        if (hasIcon) {
            const qreal sepX = currentX - 1.0 * scale;
            p.setPen(QPen(sepCol, 1.2 * scale));
            p.drawLine(QPointF(sepX, margin + 4.0 * scale), QPointF(sepX, h - margin - 4.0 * scale));
            currentX += 4.0 * scale;

            const qreal iconScaledDim = iconDim * scale;
            const QRectF iconRect(currentX, (h - iconScaledDim) / 2.0, iconScaledDim, iconScaledDim);
            icon.paint(&p, iconRect.toRect());
            currentX += iconScaledDim + 6.0 * scale;
        }

        // 3. Thumbnail
        if (hasThumb) {
            const qreal sepThumbX = currentX - 1.0 * scale;
            p.setPen(QPen(sepCol, 1.2 * scale));
            p.drawLine(QPointF(sepThumbX, margin + 4.0 * scale), QPointF(sepThumbX, h - margin - 4.0 * scale));
            currentX += 4.0 * scale;

            const qreal thumbScaledW = thumbW * scale;
            const qreal thumbScaledH = thumbH * scale;
            const QRectF thumbRect(currentX, (h - thumbScaledH) / 2.0, thumbScaledW, thumbScaledH);

            const qreal thumbRadius = (cfg.cornerRadius == 0) ? 0.0 : qMax(1.0, 3.0 * scale);
            QPainterPath thumbPath;
            thumbPath.addRoundedRect(thumbRect, thumbRadius, thumbRadius);
            p.save();
            p.setClipPath(thumbPath.intersected(pillPath));
            if (isStashed) {
                p.setOpacity(0.65);
            }
            p.drawImage(thumbRect, thumbnail);
            p.restore();

            QPen tPen(isLightBg ? QColor(0, 0, 0, 70) : QColor(255, 255, 255, 90), 1.0 * scale);
            if (isStashed) {
                tPen.setStyle(Qt::CustomDashLine);
                tPen.setDashPattern({3, 2});
            }
            p.setPen(tPen);
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(thumbRect, thumbRadius, thumbRadius);

            currentX += thumbScaledW + 6.0 * scale;
        }

        // 4. Label
        if (hasLabel) {
            if (currentX > margin + 1.0 * scale) {
                const qreal sepLabelX = currentX - 1.0 * scale;
                p.setPen(QPen(sepCol, 1.2 * scale));
                p.drawLine(QPointF(sepLabelX, margin + 4.0 * scale), QPointF(sepLabelX, h - margin - 4.0 * scale));
                currentX += 6.0 * scale;
            } else {
                currentX += 4.0 * scale;
            }

            if (cleanLabel.startsWith(QStringLiteral("●"))) {
                const qreal dotR = qMax(5.0 * scale, (h - 2 * margin) * 0.32);
                const QPointF dotCenter(currentX + dotR + 3.0 * scale, h / 2.0);
                drawHighContrastPinDot(p, dotCenter, dotR, scale);
                currentX += (dotR + 2.8 * scale) * 2.0 + 8.0 * scale;

                const QString restLabel = cleanLabel.mid(1).trimmed();
                if (!restLabel.isEmpty()) {
                    const int restW = fmLabel.horizontalAdvance(restLabel);
                    const QRectF labelRect(currentX, margin, restW + 4.0 * scale, h - 2 * margin);
                    p.setFont(labelFont);
                    QColor effLabelColor = autoTextColor;
                    if (!cfg.labelColorAuto && cfg.labelUnmarkedColor.isValid()) {
                        if (contrastRatio(effectiveBg, cfg.labelUnmarkedColor) >= 2.5) {
                            effLabelColor = cfg.labelUnmarkedColor;
                        }
                    } else if (textColor.isValid()) {
                        effLabelColor = textColor;
                    }
                    p.setPen(effLabelColor);
                    p.drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft, restLabel);
                    currentX += restW + 6.0 * scale;
                }
            } else {
                const QRectF labelRect(currentX, margin, labelSectionW * scale, h - 2 * margin);
                p.setFont(labelFont);
                QColor effLabelColor = autoTextColor;
                if (!cfg.labelColorAuto && cfg.labelUnmarkedColor.isValid()) {
                    if (contrastRatio(effectiveBg, cfg.labelUnmarkedColor) >= 2.5) {
                        effLabelColor = cfg.labelUnmarkedColor;
                    }
                } else if (textColor.isValid()) {
                    effLabelColor = textColor;
                }
                p.setPen(effLabelColor);
                p.drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft, displayLabel);
                currentX += labelSectionW * scale;
            }
        }

        if (isPlayingAudio) {
            const qreal sepSpX = currentX - 1.0 * scale;
            p.setPen(QPen(sepCol, 1.2 * scale));
            p.drawLine(QPointF(sepSpX, margin + 4.0 * scale), QPointF(sepSpX, h - margin - 4.0 * scale));

            const qreal audioAreaW = audioSectionW * scale;
            const qreal innerH = h - 2.0 * margin;
            const qreal spDim = qMin(audioAreaW - 4.0 * scale, qreal(qRound(innerH * 0.76 * audioScale)));
            const qreal spX = currentX + (audioAreaW - spDim) / 2.0;
            const qreal spY = margin + (innerH - spDim) / 2.0;
            const QRectF spRect(spX, spY, spDim, spDim);
            const QString &indicatorStyle = cfg.activeTheme.windowBadge.audioIndicatorStyle;
            const QColor themeAudioColor = cfg.activeTheme.resolveColor(cfg.activeTheme.windowBadge.audioIndicatorColor, QColor(241, 196, 15));
            drawAudioIndicator(p, spRect, indicatorStyle, themeAudioColor, effectiveBg);
            currentX += audioAreaW;
        }
    }

    p.restore();

    // Redraw crisp themed border on top to guarantee clean, sharp edges
    p.setPen(borderPen);
    p.setBrush(Qt::NoBrush);
    drawThemedShape(p, rect, badgeShape, radius, badgeChamfer * scale);

    p.end();
    return img;
}

inline QImage renderBadgeImage(const QChar &letter, const QColor &bgColor, const QColor &textColor = QColor(),
                               bool isJumpMode = false, int baseSize = 28, qreal scale = 1.0,
                               const QString &customLabel = QString(),
                               bool showIcon = false, const QIcon &icon = QIcon(),
                               bool showThumbnail = false, const QImage &thumbnail = QImage(),
                               bool isStashed = false,
                               bool isPlayingAudio = false)
{
    BadgeConfig cfg;
    cfg.windowBadgeSize = baseSize;
    cfg.jumpBadgeSize = qRound(baseSize * 1.25);
    cfg.showIcon = showIcon;
    cfg.showThumbnail = showThumbnail;
    const int effectiveSize = isJumpMode ? cfg.jumpBadgeSize : baseSize;
    return renderBadgeImage(cfg, letter, bgColor, textColor, isJumpMode, effectiveSize, scale, customLabel, icon, thumbnail, QString(), false, isStashed, isPlayingAudio);
}

inline QColor monitorAccentColor(int monitorIndex)
{
    static const QColor palette[] = {
        QColor(56, 189, 248),  // Monitor 1: Sky Blue
        QColor(245, 158, 11),  // Monitor 2: Amber Gold
        QColor(52, 211, 153),  // Monitor 3: Emerald
        QColor(167, 139, 250), // Monitor 4: Violet
        QColor(251, 113, 133), // Monitor 5: Coral Rose
    };
    const int idx = (monitorIndex >= 0) ? (monitorIndex % 5) : 0;
    return palette[idx];
}

inline QSizeF computeMonitorPillSize(const QString &label, qreal scale)
{
    if (label.trimmed().isEmpty()) {
        return QSizeF(0, 0);
    }
    QFont mf(QStringLiteral("sans-serif"));
    mf.setPixelSize(qMax(8, qRound(9.5 * scale)));
    mf.setBold(true);
    QFontMetrics fm(mf);
    const qreal dotD = qMax(4.0, 5.0 * scale);
    const qreal padX = qMax(4.0, 5.0 * scale);
    const qreal gap = qMax(3.0, 4.0 * scale);
    const qreal w = padX + dotD + gap + fm.horizontalAdvance(label.trimmed()) + padX;
    const qreal h = qMax<qreal>(fm.height() + 3.0 * scale, 14.0 * scale);
    return QSizeF(w, h);
}

inline void drawMonitorPillBadge(QPainter &p, const QRectF &pillRect, const QString &label, int monitorIndex, qreal scale)
{
    const QString clean = label.trimmed();
    if (clean.isEmpty() || !pillRect.isValid() || pillRect.isEmpty()) {
        return;
    }
    const QColor accent = monitorAccentColor(monitorIndex);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal r = qMin(4.5 * scale, pillRect.height() / 2.0);
    p.setBrush(QColor(10, 14, 22, 215));
    QColor borderCol = accent;
    borderCol.setAlpha(200);
    p.setPen(QPen(borderCol, qMax(1.0, 1.0 * scale)));
    p.drawRoundedRect(pillRect, r, r);

    const qreal dotD = qMax(4.0, 5.0 * scale);
    const qreal padX = qMax(4.0, 5.0 * scale);
    const qreal gap = qMax(3.0, 4.0 * scale);
    const QRectF dotRect(pillRect.left() + padX, pillRect.center().y() - dotD / 2.0, dotD, dotD);
    p.setPen(Qt::NoPen);
    p.setBrush(accent);
    p.drawEllipse(dotRect);

    QFont mf(QStringLiteral("sans-serif"));
    mf.setPixelSize(qMax(8, qRound(9.5 * scale)));
    mf.setBold(true);
    p.setFont(mf);
    p.setPen(QColor(240, 244, 250));
    const qreal textX = dotRect.right() + gap;
    const QRectF textRect(textX, pillRect.top(), qMax(1.0, pillRect.right() - padX - textX), pillRect.height());
    p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, clean);
    p.restore();
}

inline QSizeF computeHudPillSize(const BadgeConfig &cfg,
                                 const QString &locationText,
                                 const QString &caption,
                                 int badgeSize = 0,
                                 qreal scale = 1.0,
                                 const QString &customLabel = QString(),
                                 bool hasIcon = false,
                                 bool hasThumb = false,
                                 const QSize &thumbSize = QSize(),
                                 const QString &recentKey = QString(),
                                 bool isRecent = false,
                                 int groupCount = 0,
                                 bool isStashed = false,
                                 bool isPinned = false,
                                 bool isPlayingAudio = false,
                                 const QString &monitorLabel = QString())
{
    Q_UNUSED(isStashed);
    Q_UNUSED(isPinned);
    const int effectivePillBaseH = (badgeSize > 0) ? badgeSize : cfg.hudBadgeSize;

    const int effectiveIconSize = (cfg.hudIconSize > 0) ? cfg.hudIconSize : 24;
    const int effectiveThumbSize = (cfg.hudThumbnailSize > 0) ? cfg.hudThumbnailSize : 140;
    const int effectiveThumbW = (cfg.hudThumbnailWidth > 0) ? cfg.hudThumbnailWidth : effectiveThumbSize;
    const int effectiveThumbH = (cfg.hudThumbnailHeight > 0) ? cfg.hudThumbnailHeight : 80;
    const bool isTopOrBottom = (cfg.hudPosition == 0 || cfg.hudPosition == 1);

    const int padX = hasThumb ? qRound(12 * scale) : qRound(8 * scale);
    const int padY = hasThumb ? qRound(8 * scale) : qRound(6 * scale);
    const int gapX = qRound(8 * scale);
    const int gapY = qRound(6 * scale);

    int pillW = 0;
    int pillH = 0;
    int badgeDim = 0;
    int badgeW = 0;
    int iconDim = 0;
    int thumbW = 0;
    int thumbH = 0;
    int headerH = 0;
    int containerW = 0;
    int containerH = 0;
    int contentW = 0;

    const QString cleanRecentKey = recentKey.trimmed();
    const bool hasRecentKey = !cleanRecentKey.isEmpty();

    const QString locFam = cfg.locationFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.locationFontFamily.trimmed();
    QFont locFont(locFam);
    const int effectiveLocFontSize = (cfg.hudLocationFontSize > 0) ? cfg.hudLocationFontSize : cfg.locationFontSize;
    const int locPx = (effectiveLocFontSize > 0) ? qRound(effectiveLocFontSize * scale) : qMax(10, qRound(11 * scale));
    locFont.setPixelSize(locPx);
    locFont.setBold(true);

    const QString capFam = cfg.captionFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.captionFontFamily.trimmed();
    QFont capFont(capFam);
    const int effectiveCapFontSize = (cfg.hudCaptionFontSize > 0) ? cfg.hudCaptionFontSize : cfg.captionFontSize;
    const int capPx = (effectiveCapFontSize > 0) ? qRound(effectiveCapFontSize * scale) : qMax(9, qRound(10 * scale));
    capFont.setPixelSize(capPx);
    capFont.setBold(false);

    QFontMetrics fmLoc(locFont);
    QFontMetrics fmCap(capFont);

    const QString cleanLabel = customLabel.trimmed();
    const bool hasCustomLabel = !cleanLabel.isEmpty();

    QString line1Text;
    QString line2Text;
    int textWidth = 0;

    QFont line1Font = locFont;
    QFont line2Font = capFont;

    if (hasCustomLabel) {
        const QString labelFam = cfg.labelFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.labelFontFamily.trimmed();
        line1Font = QFont(labelFam);
        const int labelPx = (cfg.labelFontSize > 0) ? qRound(cfg.labelFontSize * scale) : qMax(10, qRound(11.5 * scale));
        line1Font.setPixelSize(labelPx);
        line1Font.setBold(true);

        line2Font = capFont;

        QFontMetrics fmLine1(line1Font);
        QFontMetrics fmLine2(line2Font);

        line1Text = cleanLabel;
        if (groupCount > 1) {
            line1Text += QStringLiteral(" (%1)").arg(groupCount);
        }
        if (fmLine1.horizontalAdvance(line1Text) > qRound(220 * scale)) {
            line1Text = fmLine1.elidedText(line1Text, Qt::ElideRight, qRound(220 * scale));
        }

        line2Text = locationText;
        if (!caption.trimmed().isEmpty()) {
            line2Text += QStringLiteral(" · ") + caption.trimmed();
        }
        if (fmLine2.horizontalAdvance(line2Text) > qRound(240 * scale)) {
            line2Text = fmLine2.elidedText(line2Text, Qt::ElideRight, qRound(240 * scale));
        }

        int w1 = fmLine1.horizontalAdvance(line1Text);
        if (isPinned && line1Text.startsWith(QStringLiteral("●"))) {
            const QString pinnedLabel = line1Text.mid(1).trimmed();
            const qreal dotR = qMax(5.0 * scale, fmLine1.xHeight() * 0.75);
            const int dotOffset = qRound((dotR + 2.8 * scale) * 2.0 + 6.0 * scale);
            w1 = fmLine1.horizontalAdvance(pinnedLabel) + dotOffset;
        }
        const int w2 = fmLine2.horizontalAdvance(line2Text);
        textWidth = qMax(w1, w2);
    } else {
        QString displayCap = caption;
        if (fmCap.horizontalAdvance(displayCap) > qRound(180 * scale)) {
            displayCap = fmCap.elidedText(displayCap, Qt::ElideRight, qRound(180 * scale));
        }

        line1Text = locationText;
        if (isRecent) {
            line1Text += QStringLiteral(" · Recent");
        }
        line2Text = displayCap;
        if (groupCount > 1 && !line2Text.isEmpty()) {
            line2Text += QStringLiteral(" (%1)").arg(groupCount);
        } else if (groupCount > 1) {
            line1Text += QStringLiteral(" (%1)").arg(groupCount);
        }

        int locWidth = fmLoc.horizontalAdvance(line1Text);
        if (isPinned && line1Text.startsWith(QStringLiteral("●"))) {
            const QString pinnedLabel = line1Text.mid(1).trimmed();
            const qreal dotR = qMax(5.0 * scale, fmLoc.xHeight() * 0.75);
            const int dotOffset = qRound((dotR + 2.8 * scale) * 2.0 + 6.0 * scale);
            locWidth = fmLoc.horizontalAdvance(pinnedLabel) + dotOffset;
        }
        const int capWidth = line2Text.isEmpty() ? 0 : fmCap.horizontalAdvance(line2Text);
        textWidth = qMax(locWidth, capWidth);
    }

    if (isPlayingAudio) {
        const qreal hudAudioScale = qBound(0.7, cfg.activeTheme.hudCard.audioIndicatorScale > 0.0 ? cfg.activeTheme.hudCard.audioIndicatorScale : 1.0, 3.0);
        textWidth += qRound(24.0 * scale * hudAudioScale);
    }
    const QString cleanMonitorLabel = monitorLabel.trimmed();
    if (!cleanMonitorLabel.isEmpty() && !(isTopOrBottom && hasThumb)) {
        const QSizeF monSz = computeMonitorPillSize(cleanMonitorLabel, scale);
        textWidth += qRound(monSz.width() + 8.0 * scale);
    }

    const QString letterFam = cfg.letterFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.letterFontFamily.trimmed();
    QFont letterFont(letterFam);
    const int effectiveLetterFontSize = (cfg.hudLetterFontSize > 0) ? cfg.hudLetterFontSize : cfg.letterFontSize;
    const int lPx = (effectiveLetterFontSize > 0) ? qRound(effectiveLetterFontSize * scale) : qMax(8, qRound(effectivePillBaseH * 0.62 * scale));
    letterFont.setPixelSize(lPx);
    letterFont.setBold(true);

    QFont rFont(letterFam);
    rFont.setBold(true);
    rFont.setPixelSize(qMax(8, qRound(lPx * 0.78)));
    QFontMetrics fmR(rFont);
    const int rKeyWidth = hasRecentKey ? (fmR.horizontalAdvance(cleanRecentKey) + qRound(10 * scale)) : 0;

    if (isTopOrBottom && hasThumb) {
        headerH = qMax(22, qRound(effectivePillBaseH * 1.05 * scale));
        badgeDim = qMax(16, headerH - qRound(4 * scale));
        badgeW = badgeDim + rKeyWidth;
        iconDim = hasIcon
            ? ((effectiveIconSize > 0) ? qMin(qRound(effectiveIconSize * scale), badgeDim) : qRound(badgeDim * 0.85))
            : 0;

        containerW = (effectiveThumbW > 0) ? qRound(effectiveThumbW * scale) : qRound(140 * scale);
        containerH = (effectiveThumbH > 0) ? qRound(effectiveThumbH * scale) : qMax(32, qRound(80 * scale));

        if (thumbSize.width() > 0 && thumbSize.height() > 0) {
            const QSize fitSize = thumbSize.scaled(QSize(containerW, containerH), Qt::KeepAspectRatio);
            thumbW = qMax(qRound(16 * scale), fitSize.width());
            thumbH = qMax(qRound(12 * scale), fitSize.height());
        } else {
            thumbH = containerH;
            thumbW = containerW;
        }

        const int minHeaderW = badgeW + (hasIcon ? (gapX + iconDim) : 0) + gapX + qRound(60 * scale);
        const int headerContentW = badgeW + (hasIcon ? (gapX + iconDim) : 0) + gapX + textWidth;
        contentW = cfg.hudCardUniformWidth ? qMax(containerW, minHeaderW) : qMax(headerContentW, containerW);

        pillW = padX + contentW + padX;
        pillH = padY + headerH + gapY + containerH + padY;
    } else {
        pillH = qMax(24, qRound(effectivePillBaseH * 1.35 * scale));
        badgeDim = qMax(16, pillH - qRound(8 * scale));
        badgeW = badgeDim + rKeyWidth;
        const int maxIconDim = qMax(12, pillH - qRound(8 * scale));
        iconDim = hasIcon
            ? ((effectiveIconSize > 0) ? qMin(qRound(effectiveIconSize * scale), maxIconDim) : qRound(badgeDim * 0.85))
            : 0;

        const int maxThumbH = qMax(14, pillH - qRound(8 * scale));
        if (hasThumb) {
            const int targetMaxW = (effectiveThumbW > 0) ? qRound(effectiveThumbW * scale) : qRound(80 * scale);
            const int targetMaxH = (effectiveThumbH > 0) ? qMin(qRound(effectiveThumbH * scale), maxThumbH) : maxThumbH;
            if (thumbSize.width() > 0 && thumbSize.height() > 0) {
                const QSize maxBox(targetMaxW, targetMaxH);
                const QSize fitSize = thumbSize.scaled(maxBox, Qt::KeepAspectRatio);
                thumbW = qMax(qRound(14 * scale), fitSize.width());
                thumbH = qMax(qRound(14 * scale), fitSize.height());
            } else {
                thumbH = targetMaxH;
                thumbW = (effectiveThumbW > 0) ? qMin(qRound(effectiveThumbW * scale), qRound(thumbH * 1.6)) : qRound(thumbH * 1.6);
            }
        } else {
            thumbW = 0;
            thumbH = 0;
        }

        int extraW = 0;
        if (hasIcon) {
            extraW += iconDim + gapX;
        }
        if (hasThumb) {
            extraW += thumbW + gapX;
        }

        pillW = padX + badgeW + extraW + gapX + textWidth + padX;
    }

    return QSizeF(static_cast<qreal>(pillW) / scale, static_cast<qreal>(pillH) / scale);
}

inline QSizeF computeHudPillSize(const QString &locationText,
                                 const QString &caption,
                                 int badgeSize = 28,
                                 qreal scale = 1.0,
                                 const QString &customLabel = QString(),
                                 bool hasIcon = false,
                                 bool hasThumb = false,
                                 const QSize &thumbSize = QSize(),
                                 const QString &recentKey = QString(),
                                 bool isRecent = false,
                                 int groupCount = 0,
                                 bool isStashed = false,
                                 bool isPinned = false,
                                 bool isPlayingAudio = false)
{
    BadgeConfig cfg;
    cfg.hudBadgeSize = badgeSize;
    cfg.hudShowIcon = hasIcon;
    cfg.hudShowThumbnail = hasThumb;
    return computeHudPillSize(cfg, locationText, caption, badgeSize, scale, customLabel, hasIcon, hasThumb, thumbSize, recentKey, isRecent, groupCount, isStashed, isPinned, isPlayingAudio);
}

inline QImage renderOffscreenTargetPill(const BadgeConfig &cfg,
                                        const QChar &letter,
                                        const QColor &bgColor,
                                        const QColor &textColor,
                                        const QString &locationText,
                                        const QString &caption,
                                        int badgeSize,
                                        qreal scale,
                                        const QString &customLabel = QString(),
                                        const QIcon &icon = QIcon(),
                                        const QImage &thumbnail = QImage(),
                                        bool isMarked = false,
                                        const QString &recentKey = QString(),
                                        bool isRecent = false,
                                        int groupCount = 0,
                                        bool isStashed = false,
                                        bool isPinned = false,
                                        bool isPlayingAudio = false,
                                        bool isSelected = false,
                                        const QString &monitorLabel = QString(),
                                        int monitorIndex = -1)
{
    Q_UNUSED(textColor);
    const int effectivePillBaseH = (badgeSize > 0) ? badgeSize : cfg.hudBadgeSize;

    const bool hasIcon = cfg.hudShowIcon && !icon.isNull();
    const bool hasThumb = cfg.hudShowThumbnail && !thumbnail.isNull();
    const int effectiveIconSize = (cfg.hudIconSize > 0) ? cfg.hudIconSize : 24;
    const int effectiveThumbSize = (cfg.hudThumbnailSize > 0) ? cfg.hudThumbnailSize : 140;
    const int effectiveThumbW = (cfg.hudThumbnailWidth > 0) ? cfg.hudThumbnailWidth : effectiveThumbSize;
    const int effectiveThumbH = (cfg.hudThumbnailHeight > 0) ? cfg.hudThumbnailHeight : 80;
    const bool isTopOrBottom = (cfg.hudPosition == 0 || cfg.hudPosition == 1);

    const int padX = hasThumb ? qRound(12 * scale) : qRound(8 * scale);
    const int padY = hasThumb ? qRound(8 * scale) : qRound(6 * scale);
    const int gapX = qRound(8 * scale);
    const int gapY = qRound(6 * scale);

    int pillW = 0;
    int pillH = 0;
    int badgeDim = 0;
    int badgeW = 0;
    int iconDim = 0;
    int thumbW = 0;
    int thumbH = 0;
    int headerH = 0;
    int containerW = 0;
    int containerH = 0;
    int contentW = 0;

    const QString cleanRecentKey = recentKey.trimmed();
    const bool hasRecentKey = !cleanRecentKey.isEmpty();

    const QString locFam = cfg.locationFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.locationFontFamily.trimmed();
    QFont locFont(locFam);
    const int effectiveLocFontSize = (cfg.hudLocationFontSize > 0) ? cfg.hudLocationFontSize : cfg.locationFontSize;
    const int locPx = (effectiveLocFontSize > 0) ? qRound(effectiveLocFontSize * scale) : qMax(10, qRound(11 * scale));
    locFont.setPixelSize(locPx);
    locFont.setBold(true);

    const QString capFam = cfg.captionFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.captionFontFamily.trimmed();
    QFont capFont(capFam);
    const int effectiveCapFontSize = (cfg.hudCaptionFontSize > 0) ? cfg.hudCaptionFontSize : cfg.captionFontSize;
    const int capPx = (effectiveCapFontSize > 0) ? qRound(effectiveCapFontSize * scale) : qMax(9, qRound(10 * scale));
    capFont.setPixelSize(capPx);
    capFont.setBold(false);

    QFontMetrics fmLoc(locFont);
    QFontMetrics fmCap(capFont);

    const QString cleanLabel = customLabel.trimmed();
    const bool hasCustomLabel = !cleanLabel.isEmpty();

    QString line1Text;
    QString line2Text;
    int textWidth = 0;

    QFont line1Font = locFont;
    QFont line2Font = capFont;

    if (hasCustomLabel) {
        const QString labelFam = cfg.labelFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.labelFontFamily.trimmed();
        line1Font = QFont(labelFam);
        const int labelPx = (cfg.labelFontSize > 0) ? qRound(cfg.labelFontSize * scale) : qMax(10, qRound(11.5 * scale));
        line1Font.setPixelSize(labelPx);
        line1Font.setBold(true);

        line2Font = capFont;

        QFontMetrics fmLine1(line1Font);
        QFontMetrics fmLine2(line2Font);

        line1Text = cleanLabel;
        if (groupCount > 1) {
            line1Text += QStringLiteral(" (%1)").arg(groupCount);
        }
        if (fmLine1.horizontalAdvance(line1Text) > qRound(220 * scale)) {
            line1Text = fmLine1.elidedText(line1Text, Qt::ElideRight, qRound(220 * scale));
        }

        line2Text = locationText;
        if (!caption.trimmed().isEmpty()) {
            line2Text += QStringLiteral(" · ") + caption.trimmed();
        }
        if (fmLine2.horizontalAdvance(line2Text) > qRound(240 * scale)) {
            line2Text = fmLine2.elidedText(line2Text, Qt::ElideRight, qRound(240 * scale));
        }

        int w1 = fmLine1.horizontalAdvance(line1Text);
        if (isPinned && line1Text.startsWith(QStringLiteral("●"))) {
            const QString pinnedLabel = line1Text.mid(1).trimmed();
            const qreal dotR = qMax(5.0 * scale, fmLine1.xHeight() * 0.75);
            const int dotOffset = qRound((dotR + 2.8 * scale) * 2.0 + 6.0 * scale);
            w1 = fmLine1.horizontalAdvance(pinnedLabel) + dotOffset;
        }
        const int w2 = fmLine2.horizontalAdvance(line2Text);
        textWidth = qMax(w1, w2);
    } else {
        QString displayCap = caption;
        if (fmCap.horizontalAdvance(displayCap) > qRound(180 * scale)) {
            displayCap = fmCap.elidedText(displayCap, Qt::ElideRight, qRound(180 * scale));
        }

        line1Text = locationText;
        if (isRecent) {
            line1Text += QStringLiteral(" · Recent");
        }
        line2Text = displayCap;
        if (groupCount > 1 && !line2Text.isEmpty()) {
            line2Text += QStringLiteral(" (%1)").arg(groupCount);
        } else if (groupCount > 1) {
            line1Text += QStringLiteral(" (%1)").arg(groupCount);
        }

        int locWidth = fmLoc.horizontalAdvance(line1Text);
        if (isPinned && line1Text.startsWith(QStringLiteral("●"))) {
            const QString pinnedLabel = line1Text.mid(1).trimmed();
            const qreal dotR = qMax(5.0 * scale, fmLoc.xHeight() * 0.75);
            const int dotOffset = qRound((dotR + 2.8 * scale) * 2.0 + 6.0 * scale);
            locWidth = fmLoc.horizontalAdvance(pinnedLabel) + dotOffset;
        }
        const int capWidth = line2Text.isEmpty() ? 0 : fmCap.horizontalAdvance(line2Text);
        textWidth = qMax(locWidth, capWidth);
    }

    if (isPlayingAudio) {
        const qreal hudAudioScale = qBound(0.7, cfg.activeTheme.hudCard.audioIndicatorScale > 0.0 ? cfg.activeTheme.hudCard.audioIndicatorScale : 1.0, 3.0);
        textWidth += qRound(24.0 * scale * hudAudioScale);
    }
    const QString cleanMonitorLabel = monitorLabel.trimmed();
    if (!cleanMonitorLabel.isEmpty() && !(isTopOrBottom && hasThumb)) {
        const QSizeF monSz = computeMonitorPillSize(cleanMonitorLabel, scale);
        textWidth += qRound(monSz.width() + 8.0 * scale);
    }

    const QString letterFam = cfg.letterFontFamily.trimmed().isEmpty() ? QStringLiteral("sans-serif") : cfg.letterFontFamily.trimmed();
    QFont letterFont(letterFam);
    const int effectiveLetterFontSize = (cfg.hudLetterFontSize > 0) ? cfg.hudLetterFontSize : cfg.letterFontSize;
    const int lPx = (effectiveLetterFontSize > 0) ? qRound(effectiveLetterFontSize * scale) : qMax(8, qRound(effectivePillBaseH * 0.62 * scale));
    letterFont.setPixelSize(lPx);
    letterFont.setBold(true);

    QFont rFont(letterFam);
    rFont.setBold(true);
    rFont.setPixelSize(qMax(8, qRound(lPx * 0.78)));
    QFontMetrics fmR(rFont);
    const int rKeyWidth = hasRecentKey ? (fmR.horizontalAdvance(cleanRecentKey) + qRound(10 * scale)) : 0;

    if (isTopOrBottom && hasThumb) {
        // Top/Bottom with thumbnail: 2-row card with [badge] [icon] [text] on row 1, and thumbnail UNDERNEATH
        headerH = qMax(22, qRound(effectivePillBaseH * 1.05 * scale));
        badgeDim = qMax(16, headerH - qRound(4 * scale));
        badgeW = badgeDim + rKeyWidth;
        iconDim = hasIcon
            ? ((effectiveIconSize > 0) ? qMin(qRound(effectiveIconSize * scale), badgeDim) : qRound(badgeDim * 0.85))
            : 0;

        containerW = (effectiveThumbW > 0) ? qRound(effectiveThumbW * scale) : qRound(140 * scale);
        containerH = (effectiveThumbH > 0) ? qRound(effectiveThumbH * scale) : qMax(32, qRound(80 * scale));

        if (thumbnail.width() > 0 && thumbnail.height() > 0) {
            const QSize fitSize = thumbnail.size().scaled(QSize(containerW, containerH), Qt::KeepAspectRatio);
            thumbW = qMax(qRound(16 * scale), fitSize.width());
            thumbH = qMax(qRound(12 * scale), fitSize.height());
        } else {
            thumbH = containerH;
            thumbW = containerW;
        }

        const int minHeaderW = badgeW + (hasIcon ? (gapX + iconDim) : 0) + gapX + qRound(60 * scale);
        const int headerContentW = badgeW + (hasIcon ? (gapX + iconDim) : 0) + gapX + textWidth;
        contentW = cfg.hudCardUniformWidth ? qMax(containerW, minHeaderW) : qMax(headerContentW, containerW);

        pillW = padX + contentW + padX;
        pillH = padY + headerH + gapY + containerH + padY;
    } else {
        // Horizontal single-row pill (Left/Right, or Top/Bottom without thumbnail)
        pillH = qMax(24, qRound(effectivePillBaseH * 1.35 * scale));
        badgeDim = qMax(16, pillH - qRound(8 * scale));
        badgeW = badgeDim + rKeyWidth;
        const int maxIconDim = qMax(12, pillH - qRound(8 * scale));
        iconDim = hasIcon
            ? ((effectiveIconSize > 0) ? qMin(qRound(effectiveIconSize * scale), maxIconDim) : qRound(badgeDim * 0.85))
            : 0;

        const int maxThumbH = qMax(14, pillH - qRound(8 * scale));
        if (hasThumb) {
            const int targetMaxW = (effectiveThumbW > 0) ? qRound(effectiveThumbW * scale) : qRound(80 * scale);
            const int targetMaxH = (effectiveThumbH > 0) ? qMin(qRound(effectiveThumbH * scale), maxThumbH) : maxThumbH;
            if (thumbnail.width() > 0 && thumbnail.height() > 0) {
                const QSize maxBox(targetMaxW, targetMaxH);
                const QSize fitSize = thumbnail.size().scaled(maxBox, Qt::KeepAspectRatio);
                thumbW = qMax(qRound(14 * scale), fitSize.width());
                thumbH = qMax(qRound(14 * scale), fitSize.height());
            } else {
                thumbH = targetMaxH;
                thumbW = (effectiveThumbW > 0) ? qMin(qRound(effectiveThumbW * scale), qRound(thumbH * 1.6)) : qRound(thumbH * 1.6);
            }
        } else {
            thumbW = 0;
            thumbH = 0;
        }

        int extraW = 0;
        if (hasIcon) {
            extraW += iconDim + gapX;
        }
        if (hasThumb) {
            extraW += thumbW + gapX;
        }

        pillW = padX + badgeW + extraW + gapX + textWidth + padX;
    }

    QImage img(pillW, pillH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const QString &cardShape = cfg.activeTheme.hudCard.shape;
    const int cardChamfer = cfg.activeTheme.resolveInt(QString::number(cfg.activeTheme.hudCard.chamferSize), 6);
    const qreal cornerRadius = (cardShape == QStringLiteral("sharp"))
        ? 0.0
        : ((cfg.activeTheme.hudCard.cornerRadius > 0)
            ? (cfg.activeTheme.hudCard.cornerRadius * 1.3 * scale)
            : ((cfg.cornerRadius == 0) ? 0.0 : qMax(1.0, cfg.cornerRadius * 1.3 * scale)));
    const qreal penInset = isSelected ? (1.5 * scale) : 0.5;
    const QRectF pillRect(penInset, penInset, pillW - 2.0 * penInset, pillH - 2.0 * penInset);
    QPainterPath bgPath;
    addThemedShapePath(bgPath, pillRect, cardShape, cornerRadius, cardChamfer * scale);

    // Drop shadow (rendered outside the card so translucent cards remain vibrant)
    const QRectF shadowRect(1.0, 2.0 * scale, pillW - 2.0, pillH - 2.0);
    QPainterPath shadowPath;
    addThemedShapePath(shadowPath, shadowRect, cardShape, cornerRadius, cardChamfer * scale);
    p.setPen(Qt::NoPen);
    p.fillPath(shadowPath.subtracted(bgPath), QColor(0, 0, 0, 140));

    const bool isCustomMarkColor = isMarked || (bgColor.isValid() && bgColor.rgb() != cfg.defaultBgColor.rgb() && bgColor.rgb() != QColor(35, 38, 41).rgb());
    const bool effectivelyMarked = isCustomMarkColor || isRecent;
    const QColor rawMarkColor = bgColor.isValid() ? bgColor : cfg.defaultBgColor;
    QColor pureMarkColor = rawMarkColor;
    pureMarkColor.setAlpha(255); // Solid, vibrant, undimmed 100% mark color

    if (isStashed && effectivelyMarked) {
        int h, s, v, a;
        pureMarkColor.getHsv(&h, &s, &v, &a);
        pureMarkColor = QColor::fromHsv(h, qRound(s * 0.75), qRound(v * 0.95), a);
    }

    const QColor themeBgNormal = cfg.activeTheme.resolveColor(cfg.activeTheme.hudCard.bgNormal, cfg.activeTheme.resolveColor(QStringLiteral("$bgCard"), QColor(22, 25, 29)));
    const QColor themeBgActive = cfg.activeTheme.resolveColor(cfg.activeTheme.hudCard.bgActive, cfg.activeTheme.resolveColor(QStringLiteral("$bgCardActive"), QColor(24, 38, 52)));
    const QColor themeBorderNormal = cfg.activeTheme.resolveColor(cfg.activeTheme.hudCard.borderNormal, cfg.activeTheme.resolveColor(QStringLiteral("$borderNormal"), QColor(255, 255, 255, 45)));
    const QColor themeBorderActive = cfg.activeTheme.resolveColor(cfg.activeTheme.hudCard.borderActive, cfg.activeTheme.resolveColor(QStringLiteral("$borderColor"), QColor(0, 195, 255)));
    const double themeOpacity = (cfg.activeTheme.hudContainer.bgOpacity > 0.05) ? cfg.activeTheme.hudContainer.bgOpacity : (cfg.opacityPercent / 100.0);

    QColor pillBg = isStashed ? QColor(16, 34, 24) : themeBgNormal;
    pillBg.setAlphaF(qBound(0.1, themeBgNormal.alphaF() * themeOpacity * (isStashed ? 0.95 : 1.0), 1.0));

    QColor borderColor = themeBorderNormal;
    QColor badgeBg;

    if (effectivelyMarked) {
        if (cfg.hudMarkColorMode == 1) { // 1 = Full mark color
            pillBg = pureMarkColor;
            pillBg.setAlphaF(qBound(0.1, themeOpacity * (isStashed ? 0.88 : 1.0), 1.0));
            const bool isLight = (perceivedLuminance(pillBg) > 0.53);
            borderColor = isLight ? QColor(0, 0, 0, 160) : QColor(255, 255, 255, 180);
            badgeBg = pureMarkColor;
        } else if (cfg.hudMarkColorMode == 2) { // 2 = Tinted mark color
            pillBg = QColor::fromRgbF(
                themeBgNormal.redF() * 0.45 + pureMarkColor.redF() * 0.55,
                themeBgNormal.greenF() * 0.45 + pureMarkColor.greenF() * 0.55,
                themeBgNormal.blueF() * 0.45 + pureMarkColor.blueF() * 0.55
            );
            pillBg.setAlphaF(qBound(0.1, themeOpacity * (isStashed ? 0.88 : 1.0), 1.0));
            borderColor = pureMarkColor;
            borderColor.setAlpha(isStashed ? 245 : 220);
            badgeBg = pureMarkColor;
        } else { // 0 = Dark card with mark border & badge (Recommended default)
            pillBg = isStashed ? QColor(16, 34, 24) : themeBgNormal;
            pillBg.setAlphaF(qBound(0.1, themeBgNormal.alphaF() * themeOpacity * (isStashed ? 0.95 : 1.0), 1.0));
            borderColor = pureMarkColor;
            borderColor.setAlpha(245);
            badgeBg = pureMarkColor;
        }
    } else if (isPinned) {
        pillBg = QColor(36, 32, 22);
        pillBg.setAlphaF(qBound(0.1, (240.0 / 255.0) * themeOpacity, 1.0));
        borderColor = QColor(241, 196, 15, 230);
        badgeBg = QColor(241, 196, 15);
    } else if (isStashed) {
        pillBg = QColor(16, 34, 24);
        pillBg.setAlphaF(qBound(0.1, themeBgNormal.alphaF() * themeOpacity * 0.95, 1.0));
        borderColor = QColor(46, 204, 113, 235);
        badgeBg = QColor(24, 56, 38);
    } else {
        pillBg = themeBgNormal;
        pillBg.setAlphaF(qBound(0.1, themeBgNormal.alphaF() * themeOpacity, 1.0));
        borderColor = (isPlayingAudio && cfg.audioHudShaderEnabled)
            ? cfg.activeTheme.resolveColor(cfg.activeTheme.hudCard.audioIndicatorColor, QColor(241, 196, 15))
            : themeBorderNormal;
        badgeBg = cfg.activeTheme.resolveColor(cfg.activeTheme.windowBadge.bgNormal, themeBgNormal);
        badgeBg.setAlpha(255);
    }

    if (isSelected) {
        pillBg = themeBgActive;
        pillBg.setAlphaF(qBound(0.1, themeBgActive.alphaF() * themeOpacity, 1.0));
        borderColor = themeBorderActive.isValid() ? themeBorderActive : QColor(0, 210, 255);
        borderColor.setAlpha(255);
        if (!isMarked && !isPinned) {
            badgeBg = borderColor;
        }
    }

    p.fillPath(bgPath, pillBg);
    QPen borderPen(borderColor, (isSelected ? 3.5 : ((isPinned || isStashed) ? 2.0 : 1.5)) * scale);
    if (isStashed && !isSelected) {
        borderPen.setStyle(Qt::CustomDashLine);
        borderPen.setDashPattern({5, 3});
    }
    p.setPen(borderPen);
    p.drawPath(bgPath);

    if (isSelected) {
        // Inner highlight ring for 3D bevel / relief effect
        QPainterPath innerBevel;
        const qreal bInset = 2.0 * scale;
        const QRectF innerRect = pillRect.adjusted(bInset, bInset, -bInset, -bInset);
        addThemedShapePath(innerBevel, innerRect, cardShape, qMax(0.0, cornerRadius - bInset), qMax(0.0, (cardChamfer - 2) * scale));
        p.setPen(QPen(QColor(255, 255, 255, 110), 1.2 * scale));
        p.setBrush(Qt::NoBrush);
        p.drawPath(innerBevel);
    }

    const QColor pillAutoText = contrastingTextColor(pillBg);
    const bool isLightPill = (pillAutoText == Qt::black) || (perceivedLuminance(pillBg) > 0.53);

    const QColor badgeAutoText = contrastingTextColor(badgeBg);
    const bool isLightBadge = (badgeAutoText == Qt::black) || (perceivedLuminance(badgeBg) > 0.53);

    const QRectF badgeRect = (isTopOrBottom && hasThumb)
        ? QRectF(padX, padY + (headerH - badgeDim) / 2.0, badgeW, badgeDim)
        : QRectF(padX, (pillH - badgeDim) / 2.0, badgeW, badgeDim);
    const QString &badgeShape = cfg.activeTheme.windowBadge.shape;
    const int innerChamfer = cfg.activeTheme.resolveInt(QString::number(cfg.activeTheme.windowBadge.chamferSize), 4);
    const qreal innerRadius = (badgeShape == QStringLiteral("sharp"))
        ? 0.0
        : ((cfg.activeTheme.windowBadge.cornerRadius > 0)
            ? (cfg.activeTheme.windowBadge.cornerRadius * scale)
            : ((cfg.cornerRadius == 0) ? 0.0 : qMax(1.0, cfg.cornerRadius * scale)));
    QPainterPath bPath;
    addThemedShapePath(bPath, badgeRect, badgeShape, innerRadius, innerChamfer * scale);
    p.fillPath(bPath, badgeBg);

    if (isStashed) {
        QPen bPen(effectivelyMarked ? pureMarkColor : QColor(46, 204, 113, 240), 1.5 * scale);
        bPen.setStyle(Qt::CustomDashLine);
        bPen.setDashPattern({4, 2});
        p.setPen(bPen);
        p.drawPath(bPath);
    } else if (effectivelyMarked) {
        // Pure undimmed badge: no dark stroke dimming the bright mark color.
        // For dark badges sitting on a dark card, draw a subtle light stroke to preserve edge definition.
        if (!isLightBadge) {
            QPen bPen(QColor(255, 255, 255, 75), 1.0 * scale);
            p.setPen(bPen);
            p.drawPath(bPath);
        }
    } else {
        QColor innerBorder = cfg.activeTheme.resolveColor(cfg.activeTheme.windowBadge.borderColor);
        if (!innerBorder.isValid()) {
            innerBorder = isLightBadge ? QColor(0, 0, 0, 140) : (isPinned ? QColor(0, 0, 0, 75) : QColor(255, 255, 255, 45));
        }
        if (cfg.fixedLetterColors && letter.isLetter()) {
            innerBorder = LeapKKeyboardOverlay::colorForLetter(letter);
            innerBorder.setAlpha(120);
        }
        QPen bPen(innerBorder, 1.0 * scale);
        p.setPen(bPen);
        p.drawPath(bPath);
    }

    QColor effLetterCol = badgeAutoText;
    if (isStashed && !effectivelyMarked) {
        effLetterCol = QColor(235, 255, 245);
    } else if (!effectivelyMarked && cfg.fixedLetterColors && letter.isLetter()) {
        effLetterCol = LeapKKeyboardOverlay::colorForLetter(letter);
    } else if (!cfg.letterColorAuto && cfg.letterColor.isValid()) {
        if (contrastRatio(badgeBg, cfg.letterColor) >= 2.5) {
            effLetterCol = cfg.letterColor;
        } else {
            effLetterCol = badgeAutoText;
        }
    }
    if (!hasRecentKey) {
        p.setFont(letterFont);
        p.setPen(effLetterCol);
        p.drawText(badgeRect, Qt::AlignCenter, QString(letter.toUpper()));
    } else {
        const QRectF lRect(badgeRect.left(), badgeRect.top(), badgeDim, badgeDim);
        p.setFont(letterFont);
        p.setPen(effLetterCol);
        p.drawText(lRect, Qt::AlignCenter, QString(letter.toUpper()));

        const qreal sepX = badgeRect.left() + badgeDim;
        p.setPen(QPen(isLightBadge ? QColor(0, 0, 0, 75) : QColor(255, 255, 255, 90), 1.0 * scale));
        p.drawLine(QPointF(sepX, badgeRect.top() + 4.0 * scale), QPointF(sepX, badgeRect.bottom() - 4.0 * scale));

        const QRectF rRect(sepX, badgeRect.top(), badgeW - badgeDim, badgeDim);
        p.setFont(rFont);
        p.setPen(effLetterCol);
        p.drawText(rRect, Qt::AlignCenter, cleanRecentKey);
    }

    int textLeft = 0;
    qreal textCenterY = 0;
    qreal textLineHeight = 0;

    if (isTopOrBottom && hasThumb) {
        // Row 1: Header [Badge] [Icon] [Text]
        int curX = padX + badgeW;
        if (hasIcon) {
            curX += gapX;
            const QRect iconRect(curX, qRound(padY + (headerH - iconDim) / 2.0), iconDim, iconDim);
            icon.paint(&p, iconRect);
            curX += iconDim;
        }
        textLeft = curX + gapX;
        textCenterY = padY + headerH / 2.0;
        textLineHeight = headerH;

        // Row 2: Window preview underneath header ("pod badges")
        const int availTextW = qMax(20, (padX + contentW) - textLeft);
        if (availTextW < textWidth) {
            textWidth = availTextW;
        }

        const qreal containerX = padX + (contentW - containerW) / 2.0;
        const qreal containerY = padY + headerH + gapY;
        const QRectF containerRect(containerX, containerY, containerW, containerH);
        const qreal thumbRadius = (cfg.cornerRadius == 0) ? 0.0 : qMax(2.0, 6.0 * scale);

        // Container well / background for the thumbnail
        QPainterPath cPath;
        cPath.addRoundedRect(containerRect, thumbRadius, thumbRadius);
        p.save();
        p.setClipPath((padX >= 2 && padY >= 2) ? cPath : cPath.intersected(bgPath));
        p.fillPath(cPath, QColor(0, 0, 0, 70));

        // Center thumbnail within container preserving aspect ratio
        const qreal thumbX = containerRect.left() + (containerW - thumbW) / 2.0;
        const qreal thumbY = containerRect.top() + (containerH - thumbH) / 2.0;
        const QRectF thumbRect(thumbX, thumbY, thumbW, thumbH);
        QPainterPath tPath;
        tPath.addRoundedRect(thumbRect, thumbRadius, thumbRadius);
        p.setClipPath((padX >= 2 && padY >= 2) ? tPath : tPath.intersected(bgPath));
        if (isStashed) {
            p.setOpacity(0.65);
        }
        p.drawImage(thumbRect, thumbnail);
        QPen tPen(isStashed ? QColor(46, 204, 113, 180) : (isLightPill ? QColor(0, 0, 0, 80) : QColor(255, 255, 255, 80)), 1.0 * scale);
        if (isStashed) {
            tPen.setStyle(Qt::CustomDashLine);
            tPen.setDashPattern({4, 2});
        }
        p.setPen(tPen);
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(thumbRect, thumbRadius, thumbRadius);
        if (!cleanMonitorLabel.isEmpty()) {
            const QSizeF monSz = computeMonitorPillSize(cleanMonitorLabel, scale);
            const qreal monPad = qMax(4.0, 5.0 * scale);
            if (monSz.width() + monPad * 2.0 <= thumbRect.width() && monSz.height() + monPad * 2.0 <= thumbRect.height()) {
                const QRectF monRect(thumbRect.right() - monPad - monSz.width(),
                                     thumbRect.bottom() - monPad - monSz.height(),
                                     monSz.width(), monSz.height());
                drawMonitorPillBadge(p, monRect, cleanMonitorLabel, monitorIndex, scale);
            }
        }
        p.restore();
    } else {
        // Horizontal single-row pill (Left/Right, or Top/Bottom without thumbnail)
        // Order: [Badge] -> [Icon] -> [Preview] -> [Text]
        int curX = padX + badgeW;
        if (hasIcon) {
            curX += gapX;
            const QRect iconRect(curX, qRound((pillH - iconDim) / 2.0), iconDim, iconDim);
            icon.paint(&p, iconRect);
            curX += iconDim;
        }
        if (hasThumb) {
            curX += gapX;
            const QRectF thumbRect(curX, (pillH - thumbH) / 2.0, thumbW, thumbH);
            const qreal thumbRadius = (cfg.cornerRadius == 0) ? 0.0 : qMax(2.0, 6.0 * scale);
            QPainterPath tPath;
            tPath.addRoundedRect(thumbRect, thumbRadius, thumbRadius);
            p.save();
            p.setClipPath((padY >= 2) ? tPath : tPath.intersected(bgPath));
            if (isStashed) {
                p.setOpacity(0.65);
            }
            p.drawImage(thumbRect, thumbnail);
            QPen tPen(isStashed ? QColor(46, 204, 113, 180) : (isLightPill ? QColor(0, 0, 0, 80) : QColor(255, 255, 255, 80)), 1.0 * scale);
            if (isStashed) {
                tPen.setStyle(Qt::CustomDashLine);
                tPen.setDashPattern({4, 2});
            }
            p.setPen(tPen);
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(thumbRect, thumbRadius, thumbRadius);
            p.restore();
            curX += thumbW;
        }
        textLeft = curX + gapX;
        textCenterY = pillH / 2.0;
        textLineHeight = pillH;
    }

    const QColor themeTextPrimary = cfg.activeTheme.resolveColor(QStringLiteral("$textPrimary"), isLightPill ? QColor(20, 20, 20) : QColor(230, 235, 240));
    const QColor themeTextSecondary = cfg.activeTheme.resolveColor(QStringLiteral("$textSecondary"), isLightPill ? QColor(70, 75, 85) : QColor(160, 170, 185));

    QColor line1Color;
    QColor line2Color;

    if (isPinned) {
        line1Color = (cfg.locationColorAuto || !cfg.locationColor.isValid()) ? QColor(241, 196, 15) : cfg.locationColor;
        line2Color = (cfg.captionColorAuto || !cfg.captionColor.isValid()) ? themeTextSecondary : cfg.captionColor;
    } else if (isStashed) {
        if (hasCustomLabel) {
            line1Color = (cfg.labelColorAuto || !cfg.labelUnmarkedColor.isValid()) ? themeTextPrimary : cfg.labelUnmarkedColor;
            line2Color = (cfg.locationColorAuto || !cfg.locationColor.isValid()) ? QColor(46, 204, 113) : cfg.locationColor;
        } else {
            line1Color = (cfg.locationColorAuto || !cfg.locationColor.isValid()) ? QColor(46, 204, 113) : cfg.locationColor;
            line2Color = (cfg.captionColorAuto || !cfg.captionColor.isValid()) ? themeTextPrimary : cfg.captionColor;
        }
    } else if (hasCustomLabel) {
        line1Color = (cfg.labelColorAuto || !cfg.labelUnmarkedColor.isValid()) ? themeTextPrimary : cfg.labelUnmarkedColor;
        line2Color = (cfg.locationColorAuto || !cfg.locationColor.isValid()) ? themeTextSecondary : cfg.locationColor;
    } else {
        line1Color = (cfg.locationColorAuto || !cfg.locationColor.isValid()) ? themeTextSecondary : cfg.locationColor;
        line2Color = (cfg.captionColorAuto || !cfg.captionColor.isValid()) ? themeTextPrimary : cfg.captionColor;
    }

    if (isPinned && line1Text.startsWith(QStringLiteral("●"))) {
        const QString pinnedLabel = line1Text.mid(1).trimmed();
        QFontMetrics fm1(line1Font);
        const qreal dotR = qMax(5.0 * scale, fm1.xHeight() * 0.75);
        const qreal dotY = line2Text.isEmpty()
            ? ((isTopOrBottom && hasThumb) ? padY + textLineHeight / 2.0 : textCenterY)
            : qRound(textCenterY - fm1.height() * 0.45);
        const QPointF dotCenter(textLeft + dotR + 2.0 * scale, dotY);
        drawHighContrastPinDot(p, dotCenter, dotR, scale);

        const int dotOffset = qRound((dotR + 2.8 * scale) * 2.0 + 6.0 * scale);
        if (line2Text.isEmpty()) {
            const QRectF locRect(textLeft + dotOffset, (isTopOrBottom && hasThumb) ? padY : 0, textWidth - dotOffset, textLineHeight);
            p.setFont(line1Font);
            p.setPen(line1Color);
            p.drawText(locRect, Qt::AlignVCenter | Qt::AlignLeft, pinnedLabel);
        } else {
            QFontMetrics fm2(line2Font);
            const QRectF r1(textLeft + dotOffset, qRound(textCenterY - fm1.height() * 0.95), textWidth - dotOffset, fm1.height());
            const QRectF r2(textLeft, qRound(textCenterY + fm2.height() * 0.05), textWidth, fm2.height());

            p.setFont(line1Font);
            p.setPen(line1Color);
            p.drawText(r1, Qt::AlignLeft | Qt::AlignVCenter, pinnedLabel);

            p.setFont(line2Font);
            p.setPen(line2Color);
            p.drawText(r2, Qt::AlignLeft | Qt::AlignVCenter, line2Text);
        }
    } else if (line2Text.isEmpty()) {
        const QRectF locRect(textLeft, (isTopOrBottom && hasThumb) ? padY : 0, textWidth, textLineHeight);
        p.setFont(line1Font);
        p.setPen(line1Color);
        p.drawText(locRect, Qt::AlignVCenter | Qt::AlignLeft, line1Text);
    } else {
        QFontMetrics fm1(line1Font);
        QFontMetrics fm2(line2Font);
        const QRectF r1(textLeft, qRound(textCenterY - fm1.height() * 0.95), textWidth, fm1.height());
        const QRectF r2(textLeft, qRound(textCenterY + fm2.height() * 0.05), textWidth, fm2.height());

        p.setFont(line1Font);
        p.setPen(line1Color);
        p.drawText(r1, Qt::AlignLeft | Qt::AlignVCenter, line1Text);

        p.setFont(line2Font);
        p.setPen(line2Color);
        p.drawText(r2, Qt::AlignLeft | Qt::AlignVCenter, line2Text);
    }

    if (isPlayingAudio) {
        QFontMetrics fm1(line1Font);
        const QString l1Display = (isPinned && line1Text.startsWith(QStringLiteral("●"))) ? line1Text.mid(1).trimmed() : line1Text;
        const int l1W = fm1.horizontalAdvance(l1Display);
        const int dotOffset = (isPinned && line1Text.startsWith(QStringLiteral("●")))
            ? qRound((qMax(5.0 * scale, fm1.xHeight() * 0.75) + 2.8 * scale) * 2.0 + 6.0 * scale)
            : 0;
        const qreal hudAudioScale = qBound(0.7, cfg.activeTheme.hudCard.audioIndicatorScale > 0.0 ? cfg.activeTheme.hudCard.audioIndicatorScale : 1.0, 3.0);
        const qreal spDim = qRound(qMax(18.0 * scale, fm1.xHeight() * 2.0) * hudAudioScale);
        const qreal spX = textLeft + dotOffset + l1W + 8.0 * scale;
        const qreal spY = line2Text.isEmpty()
            ? ((isTopOrBottom && hasThumb) ? padY + (textLineHeight - spDim) / 2.0 : (pillH - spDim) / 2.0)
            : qRound(textCenterY - fm1.height() * 0.95 + (fm1.height() - spDim) / 2.0);
        const QRectF spRect(spX, spY, spDim, spDim);
        const QString &hudAudioStyle = cfg.activeTheme.hudCard.audioIndicatorStyle;
        const QColor themeAudioColor = cfg.activeTheme.resolveColor(cfg.activeTheme.hudCard.audioIndicatorColor, QColor(241, 196, 15));
        drawAudioIndicator(p, spRect, hudAudioStyle, themeAudioColor, pillBg);
    }

    if (!cleanMonitorLabel.isEmpty() && !(isTopOrBottom && hasThumb)) {
        QFontMetrics fm1(line1Font);
        const QString l1Display = (isPinned && line1Text.startsWith(QStringLiteral("●"))) ? line1Text.mid(1).trimmed() : line1Text;
        const int l1W = fm1.horizontalAdvance(l1Display);
        const int dotOffset = (isPinned && line1Text.startsWith(QStringLiteral("●")))
            ? qRound((qMax(5.0 * scale, fm1.xHeight() * 0.75) + 2.8 * scale) * 2.0 + 6.0 * scale)
            : 0;
        const qreal hudAudioScale = qBound(0.7, cfg.activeTheme.hudCard.audioIndicatorScale > 0.0 ? cfg.activeTheme.hudCard.audioIndicatorScale : 1.0, 3.0);
        const qreal audioExtra = isPlayingAudio ? (qRound(qMax(18.0 * scale, fm1.xHeight() * 2.0) * hudAudioScale) + 8.0 * scale) : 0.0;
        const QSizeF monSz = computeMonitorPillSize(cleanMonitorLabel, scale);
        const qreal monX = textLeft + dotOffset + l1W + audioExtra + 8.0 * scale;
        const qreal monY = line2Text.isEmpty()
            ? ((pillH - monSz.height()) / 2.0)
            : qRound(textCenterY - fm1.height() * 0.95 + (fm1.height() - monSz.height()) / 2.0);
        const QRectF monRect(monX, monY, monSz.width(), monSz.height());
        drawMonitorPillBadge(p, monRect, cleanMonitorLabel, monitorIndex, scale);
    }

    // Redraw themed card border on top to guarantee clean, sharp edges
    p.setPen(borderPen);
    p.setBrush(Qt::NoBrush);
    p.drawPath(bgPath);

    p.end();
    return img;
}

inline QImage renderOffscreenTargetPill(const QChar &letter,
                                        const QColor &bgColor,
                                        const QColor &textColor,
                                        const QString &locationText,
                                        const QString &caption,
                                        int badgeSize,
                                        qreal scale,
                                        const QString &customLabel = QString(),
                                        bool showIcon = false, const QIcon &icon = QIcon(),
                                        bool showThumbnail = false, const QImage &thumbnail = QImage(),
                                        bool isMarked = false,
                                        const QString &recentKey = QString(),
                                        bool isRecent = false,
                                        int groupCount = 0,
                                        bool isStashed = false,
                                        bool isPinned = false,
                                        bool isPlayingAudio = false,
                                        bool isSelected = false)
{
    BadgeConfig cfg;
    cfg.hudBadgeSize = badgeSize;
    cfg.showIcon = showIcon;
    cfg.showThumbnail = showThumbnail;
    return renderOffscreenTargetPill(cfg, letter, bgColor, textColor, locationText, caption, badgeSize, scale, customLabel, icon, thumbnail, isMarked, recentKey, isRecent, groupCount, isStashed, isPinned, isPlayingAudio, isSelected);
}

inline QSizeF computeTilingPresetPillSize(const BadgeConfig &cfg,
                                         const LeapKTiling::TilingPreset &preset,
                                         qreal scale,
                                         bool isActive = false)
{
    const QString locText = preset.description;
    const QString capText = preset.name;
    const QString customLabel = QStringLiteral("%1 %2").arg(preset.iconDiagram, preset.name);
    return computeHudPillSize(cfg, locText, capText, cfg.hudBadgeSize, scale, customLabel, false, false, QSize(), QString(), isActive, 0, false, false, false);
}

inline QImage renderTilingPresetPill(const BadgeConfig &cfg,
                                     const LeapKTiling::TilingPreset &preset,
                                     qreal scale,
                                     bool isActive = false,
                                     bool isSelected = false)
{
    const QColor bgCol = isActive ? QColor(46, 204, 113) : (preset.isFloatAction() ? QColor(231, 76, 60) : (preset.id == QStringLiteral("kde-custom") ? QColor(142, 68, 173) : QColor(52, 152, 219)));
    const QString locText = preset.description;
    const QString capText = preset.name;
    const QString customLabel = QStringLiteral("%1 %2").arg(preset.iconDiagram, preset.name);
    return renderOffscreenTargetPill(cfg, preset.triggerKey, bgCol, Qt::white, locText, capText, cfg.hudBadgeSize, scale, customLabel, QIcon(), QImage(), isActive, QString(), false, 0, false, false, false, isSelected);
}

inline QImage renderFloatingPillImage(const QString &text,
                                     qreal scale,
                                     const QColor &bgColor = QColor(),
                                     const QColor &textColor = QColor(),
                                     int fontSizePt = 12,
                                     qreal maxAllowedWidth = 0.0,
                                     const LeapKTheme::Theme &theme = LeapKTheme::Theme(),
                                     const QString &shapeOverride = QString())
{
    const QString fontFam = QStringLiteral("sans-serif");
    QFont font(fontFam);
    const int px = qMax(12, qRound(fontSizePt * 1.25 * scale));
    font.setPixelSize(px);
    font.setWeight(QFont::Medium);
    font.setStyleStrategy(QFont::PreferAntialias);
    QFontMetrics fm(font);

    QFont keyFont(fontFam);
    keyFont.setPixelSize(px);
    keyFont.setBold(true);
    keyFont.setStyleStrategy(QFont::PreferAntialias);
    QFontMetrics fmKey(keyFont);

    struct Chunk {
        QString text;
        bool isKey;
        bool isSep;
        int width;
    };
    QList<Chunk> chunks;

    int idx = 0;
    const int len = text.length();
    int totalContentWidth = 0;

    while (idx < len) {
        if (text[idx] == QLatin1Char('[')) {
            int closeIdx = text.indexOf(QLatin1Char(']'), idx);
            if (closeIdx != -1) {
                QString keyStr = text.mid(idx, closeIdx - idx + 1);
                int w = fmKey.horizontalAdvance(keyStr);
                chunks.append({keyStr, true, false, w});
                totalContentWidth += w;
                idx = closeIdx + 1;
                continue;
            }
        }

        if (text[idx] == QChar(0x2022) || text[idx] == QLatin1Char(0xB7)) { // • or ·
            QString sepStr = QString(text[idx]);
            int w = fm.horizontalAdvance(sepStr);
            chunks.append({sepStr, false, true, w});
            totalContentWidth += w;
            idx++;
            continue;
        }

        int nextSpecial = len;
        int n1 = text.indexOf(QLatin1Char('['), idx);
        int n2 = text.indexOf(QChar(0x2022), idx);
        int n3 = text.indexOf(QLatin1Char(0xB7), idx);
        if (n1 != -1 && n1 < nextSpecial) nextSpecial = n1;
        if (n2 != -1 && n2 < nextSpecial) nextSpecial = n2;
        if (n3 != -1 && n3 < nextSpecial) nextSpecial = n3;

        QString regStr = text.mid(idx, nextSpecial - idx);
        int w = fm.horizontalAdvance(regStr);
        chunks.append({regStr, false, false, w});
        totalContentWidth += w;
        idx = nextSpecial;
    }

    const bool isShortBadge = (text.length() <= 2);
    const int padX = isShortBadge ? qRound(14 * scale) : qRound(22 * scale);
    const int padY = qRound(9 * scale);
    const int lineH = qMax(fm.height(), fmKey.height());

    int imgW = totalContentWidth + 2 * padX;
    if (isShortBadge) {
        imgW = qMax(imgW, lineH + 2 * padY);
    }
    if (maxAllowedWidth > 0.0 && imgW > qRound(maxAllowedWidth)) {
        imgW = qRound(maxAllowedWidth);
    }
    const int imgH = lineH + 2 * padY;

    QImage img(qMax(1, imgW), qMax(1, imgH), QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal margin = 1.5 * scale;
    const QRectF rect(margin, margin, imgW - 2 * margin, imgH - 2 * margin);

    // Resolve shape from theme or override
    QString effShape = shapeOverride;
    if (effShape.isEmpty()) {
        effShape = isShortBadge
            ? (theme.windowBadge.shape.isEmpty() ? QStringLiteral("pill") : theme.windowBadge.shape)
            : (theme.hudContainer.shape.isEmpty() ? QStringLiteral("pill") : theme.hudContainer.shape);
    }

    const int chamferPx = qRound(((isShortBadge ? theme.windowBadge.chamferSize : theme.hudContainer.chamferSize) > 0
                                  ? (isShortBadge ? theme.windowBadge.chamferSize : theme.hudContainer.chamferSize)
                                  : 6) * scale);
    const int cornerRadiusPx = qRound(((isShortBadge ? theme.windowBadge.cornerRadius : theme.hudContainer.cornerRadius) > 0
                                       ? (isShortBadge ? theme.windowBadge.cornerRadius : theme.hudContainer.cornerRadius)
                                       : 8) * scale);
    const qreal radius = (effShape == QStringLiteral("sharp"))
        ? 0.0
        : ((effShape == QStringLiteral("pill") || effShape == QStringLiteral("circle"))
            ? (rect.height() / 2.0)
            : cornerRadiusPx);

    // Effective background color & contrast
    const QColor effectiveBg = bgColor.isValid() ? bgColor : theme.surfaceBackgroundColor();
    const bool isLightBg = (perceivedLuminance(effectiveBg) > 0.53);

    // Drop shadow
    if (theme.hudContainer.shadowEnabled) {
        p.setPen(Qt::NoPen);
        const QColor shadowCol = theme.resolveColor(theme.hudContainer.shadowColor, QColor(0, 0, 0, 110));
        p.setBrush(shadowCol);
        drawThemedShape(p, rect.translated(0, 2.0 * scale), effShape, radius, chamferPx);
    }

    // Border color and width
    QColor borderColor = theme.resolveColor(isShortBadge ? theme.windowBadge.borderColor : theme.hudContainer.borderColor);
    if (!borderColor.isValid()) {
        borderColor = isLightBg ? QColor(0, 0, 0, 45) : QColor(255, 255, 255, 45);
    }
    const qreal bw = qMax(1.0, ((isShortBadge ? theme.windowBadge.borderWidth : theme.hudContainer.borderWidth) > 0.0
                                ? (isShortBadge ? theme.windowBadge.borderWidth : theme.hudContainer.borderWidth)
                                : 1.0) * scale);

    // Pill background & themed shape
    p.setBrush(effectiveBg);
    p.setPen(QPen(borderColor, bw));
    drawThemedShape(p, rect, effShape, radius, chamferPx);

    // Clip to shape interior
    p.save();
    QPainterPath clipPath;
    LeapKTheme::addThemedShapePath(clipPath, rect.adjusted(padX / 2.0, 0, -padX / 2.0, 0), effShape, radius, chamferPx);
    p.setClipPath(clipPath);

    int curX = qMax(padX, (imgW - totalContentWidth) / 2);
    const int baseLineY = (imgH - lineH) / 2 + fm.ascent();

    // Text & Keycap typography colors
    QColor effTextColor = textColor;
    if (!effTextColor.isValid()) {
        effTextColor = theme.resolveColor(QStringLiteral("$textPrimary"), isLightBg ? QColor(25, 30, 40) : QColor(240, 240, 245));
    }

    QColor keyColor = theme.resolveColor(theme.hintsBar.keyColor);
    if (!keyColor.isValid()) {
        keyColor = theme.primaryAccentColor();
    }
    if (!keyColor.isValid()) {
        keyColor = QColor(80, 215, 255); // Vibrant cyan keycap highlight
    }
    if (isLightBg && contrastRatio(effectiveBg, keyColor) < 3.0) {
        keyColor = theme.resolveColor(QStringLiteral("$accentColor"), QColor(20, 110, 190));
    }

    const QColor sepColor = isLightBg ? QColor(76, 86, 106, 160) : QColor(140, 150, 165);

    for (const Chunk &c : chunks) {
        if (c.isKey) {
            p.setFont(keyFont);
            p.setPen(keyColor);
        } else if (c.isSep) {
            p.setFont(font);
            p.setPen(sepColor);
        } else {
            p.setFont(font);
            p.setPen(effTextColor);
        }
        p.drawText(curX, baseLineY, c.text);
        curX += c.width;
    }
    p.restore();
    p.end();

    return img;
}

inline QImage renderHudDividerLine(const QSizeF &size, qreal scale, bool isVertical = true)
{
    const int w = qMax(1, qRound(size.width() * scale));
    const int h = qMax(1, qRound(size.height() * scale));
    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    if (isVertical) {
        const qreal midX = w / 2.0;
        // Outer soft glow line
        QPen glowPen(QColor(255, 255, 255, 45), qMax(2.0, 3.5 * scale), Qt::SolidLine, Qt::RoundCap);
        p.setPen(glowPen);
        p.drawLine(QPointF(midX, 3.0 * scale), QPointF(midX, h - 3.0 * scale));

        // Core bright line
        QPen corePen(QColor(255, 255, 255, 180), qMax(1.0, 1.5 * scale), Qt::SolidLine, Qt::RoundCap);
        p.setPen(corePen);
        p.drawLine(QPointF(midX, 3.0 * scale), QPointF(midX, h - 3.0 * scale));
    } else {
        const qreal midY = h / 2.0;
        // Outer soft glow line
        QPen glowPen(QColor(255, 255, 255, 45), qMax(2.0, 3.5 * scale), Qt::SolidLine, Qt::RoundCap);
        p.setPen(glowPen);
        p.drawLine(QPointF(3.0 * scale, midY), QPointF(w - 3.0 * scale, midY));

        // Core bright line
        QPen corePen(QColor(255, 255, 255, 180), qMax(1.0, 1.5 * scale), Qt::SolidLine, Qt::RoundCap);
        p.setPen(corePen);
        p.drawLine(QPointF(3.0 * scale, midY), QPointF(w - 3.0 * scale, midY));
    }

    p.end();
    return img;
}

inline QImage renderHudActiveMarkerLine(const QSizeF &size, qreal scale, const QColor &accentColor, bool isVertical = true)
{
    const int w = qMax(1, qRound(size.width() * scale));
    const int h = qMax(1, qRound(size.height() * scale));
    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor coreColor = accentColor.isValid() ? accentColor : QColor(0, 195, 255);
    QColor glowColor = coreColor;
    glowColor.setAlpha(95);
    QColor outerGlow = coreColor;
    outerGlow.setAlpha(40);

    if (isVertical) {
        const qreal midX = w / 2.0;
        // Outer soft glow
        p.setPen(QPen(outerGlow, qMax(4.0, 7.0 * scale), Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(midX, 2.0 * scale), QPointF(midX, h - 2.0 * scale));

        // Inner glow
        p.setPen(QPen(glowColor, qMax(2.5, 4.5 * scale), Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(midX, 2.0 * scale), QPointF(midX, h - 2.0 * scale));

        // Core bright line
        p.setPen(QPen(coreColor, qMax(1.5, 2.5 * scale), Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(midX, 2.0 * scale), QPointF(midX, h - 2.0 * scale));
    } else {
        const qreal midY = h / 2.0;
        p.setPen(QPen(outerGlow, qMax(4.0, 7.0 * scale), Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(2.0 * scale, midY), QPointF(w - 2.0 * scale, midY));

        p.setPen(QPen(glowColor, qMax(2.5, 4.5 * scale), Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(2.0 * scale, midY), QPointF(w - 2.0 * scale, midY));

        p.setPen(QPen(coreColor, qMax(1.5, 2.5 * scale), Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(2.0 * scale, midY), QPointF(w - 2.0 * scale, midY));
    }

    p.end();
    return img;
}

inline QImage renderHudElevationShadow(const QSizeF &cardSize, qreal scale, qreal cornerRadius, qreal shadowPad = 24.0)
{
    const int pad = qMax(1, qRound(shadowPad * scale));
    const int w = qMax(1, qRound(cardSize.width() * scale) + 2 * pad);
    const int h = qMax(1, qRound(cardSize.height() * scale) + 2 * pad);
    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal r = (cornerRadius > 0.0) ? cornerRadius * scale : 6.0 * scale;
    const qreal cw = cardSize.width() * scale;
    const qreal ch = cardSize.height() * scale;
    const qreal baseY = 6.0 * scale;

    const struct Pass {
        qreal expand;
        qreal offsetY;
        int alpha;
    } passes[] = {
        {18.0 * scale, 12.0 * scale, 28},
        {12.0 * scale, 9.0 * scale, 50},
        {6.0 * scale, 6.0 * scale, 75},
        {2.0 * scale, 3.0 * scale, 110}
    };

    for (const auto &pass : passes) {
        const QRectF sRect(pad - pass.expand, pad + baseY + pass.offsetY - pass.expand,
                           cw + 2.0 * pass.expand, ch + 2.0 * pass.expand);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, pass.alpha));
        p.drawRoundedRect(sRect, r + pass.expand, r + pass.expand);
    }

    p.end();
    return img;
}

inline QImage renderHudCardHighlightOverlay(const QSizeF &cardSize,
                                            const BadgeConfig &cfg,
                                            qreal scale)
{
    const int pillW = qMax(1, qRound(cardSize.width() * scale));
    const int pillH = qMax(1, qRound(cardSize.height() * scale));
    QImage img(pillW, pillH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QString &cardShape = cfg.activeTheme.hudCard.shape;
    const int cardChamfer = cfg.activeTheme.resolveInt(QString::number(cfg.activeTheme.hudCard.chamferSize), 6);
    const qreal cornerRadius = (cardShape == QStringLiteral("sharp"))
        ? 0.0
        : ((cfg.activeTheme.hudCard.cornerRadius > 0)
            ? (cfg.activeTheme.hudCard.cornerRadius * 1.3 * scale)
            : ((cfg.cornerRadius == 0) ? 0.0 : qMax(1.0, cfg.cornerRadius * 1.3 * scale)));
    const qreal penInset = 1.5 * scale;
    const QRectF pillRect(penInset, penInset, qMax(1.0, pillW - 2.0 * penInset), qMax(1.0, pillH - 2.0 * penInset));
    QPainterPath bgPath;
    addThemedShapePath(bgPath, pillRect, cardShape, cornerRadius, cardChamfer * scale);

    QColor borderColor = cfg.activeTheme.resolveColor(
        cfg.activeTheme.hudCard.borderActive,
        cfg.activeTheme.resolveColor(QStringLiteral("$borderColor"), QColor(0, 195, 255)));
    if (!borderColor.isValid()) {
        borderColor = QColor(0, 210, 255);
    }
    borderColor.setAlpha(255);

    // Inner bevel + bold active border (transparent interior keeps thumbnail razor-sharp)
    QPainterPath innerBevel;
    const qreal bInset = 2.0 * scale;
    const QRectF innerRect = pillRect.adjusted(bInset, bInset, -bInset, -bInset);
    addThemedShapePath(innerBevel, innerRect, cardShape, qMax(0.0, cornerRadius - bInset), qMax(0.0, (cardChamfer - 2) * scale));
    p.setPen(QPen(QColor(255, 255, 255, 110), 1.2 * scale));
    p.setBrush(Qt::NoBrush);
    p.drawPath(innerBevel);

    p.setPen(QPen(borderColor, 3.5 * scale));
    p.drawPath(bgPath);

    p.end();
    return img;
}

inline QRectF computeActiveMarkerRect(const QList<QRectF> &rects,
                                      int insertIndex,
                                      int hudPosition = 0,
                                      qreal gap = 12.0,
                                      int dividerAfterIndex = -1)
{
    if (rects.isEmpty()) {
        return QRectF();
    }

    const int clampedPos = qBound(0, hudPosition, 3);
    const bool isHorizontal = (clampedPos == 0 || clampedPos == 1);
    const int idx = qBound(0, insertIndex, rects.size());

    if (isHorizontal) {
        const qreal markerBoxW = 14.0;
        qreal mx = 0.0;
        qreal my = 0.0;
        qreal mh = 0.0;

        if (idx == 0) {
            const QRectF &first = rects.first();
            const qreal midX = first.left() - gap;
            mx = midX - markerBoxW / 2.0;
            my = first.top() + 3.0;
            mh = qMax(16.0, first.height() - 6.0);
        } else if (idx >= rects.size()) {
            const QRectF &last = rects.last();
            const qreal midX = last.right() + gap;
            mx = midX - markerBoxW / 2.0;
            my = last.top() + 3.0;
            mh = qMax(16.0, last.height() - 6.0);
        } else {
            const QRectF &prev = rects.at(idx - 1);
            const QRectF &next = rects.at(idx);
            if (qAbs(prev.top() - next.top()) < 15.0) {
                // Same row
                qreal midX = (prev.right() + next.left()) / 2.0;
                if (dividerAfterIndex == idx - 1) {
                    midX = (midX + next.left()) / 2.0;
                }
                mx = midX - markerBoxW / 2.0;
                my = qMin(prev.top(), next.top()) + 3.0;
                mh = qMax(16.0, qMax(prev.height(), next.height()) - 6.0);
            } else {
                // Row wrapped: at beginning of next row
                const qreal midX = next.left() - gap;
                mx = midX - markerBoxW / 2.0;
                my = next.top() + 3.0;
                mh = qMax(16.0, next.height() - 6.0);
            }
        }
        return QRectF(mx, my, markerBoxW, mh);
    } else {
        // Vertical layout: 2 = Left, 3 = Right
        const qreal markerBoxH = 14.0;
        qreal mx = 0.0;
        qreal my = 0.0;
        qreal mw = 0.0;

        if (idx == 0) {
            const QRectF &first = rects.first();
            const qreal midY = first.top() - gap;
            my = midY - markerBoxH / 2.0;
            mx = first.left() + 3.0;
            mw = qMax(16.0, first.width() - 6.0);
        } else if (idx >= rects.size()) {
            const QRectF &last = rects.last();
            const qreal midY = last.bottom() + gap;
            my = midY - markerBoxH / 2.0;
            mx = last.left() + 3.0;
            mw = qMax(16.0, last.width() - 6.0);
        } else {
            const QRectF &prev = rects.at(idx - 1);
            const QRectF &next = rects.at(idx);
            if (qAbs(prev.left() - next.left()) < 15.0) {
                // Same column
                qreal midY = (prev.bottom() + next.top()) / 2.0;
                if (dividerAfterIndex == idx - 1) {
                    midY = (midY + next.top()) / 2.0;
                }
                my = midY - markerBoxH / 2.0;
                mx = qMin(prev.left(), next.left()) + 3.0;
                mw = qMax(16.0, qMax(prev.width(), next.width()) - 6.0);
            } else {
                // Column wrapped: at top of next col
                const qreal midY = next.top() - gap;
                my = midY - markerBoxH / 2.0;
                mx = next.left() + 3.0;
                mw = qMax(16.0, next.width() - 6.0);
            }
        }
        return QRectF(mx, my, mw, markerBoxH);
    }
}

inline QList<QRectF> computeCardDeckPositionsHorizontal(const QList<QSizeF> &pillSizes,
                                                        const QRectF &screenRect,
                                                        int hudPosition = 0,
                                                        qreal margin = 24.0,
                                                        qreal gap = 12.0,
                                                        qreal rowGap = -1.0,
                                                        int activePillIndex = -1)
{
    const int N = pillSizes.size();
    if (N == 0) {
        return {};
    }

    QList<QRectF> result;
    result.resize(N);

    const qreal availWidth = qMax(60.0, screenRect.width() - 2.0 * margin);
    const qreal availHeight = qMax(60.0, screenRect.height() - 2.0 * margin);
    const qreal vGap = (rowGap >= 0.0) ? rowGap : gap;

    qreal maxCardHeight = 0.0;
    for (const QSizeF &sz : pillSizes) {
        maxCardHeight = qMax(maxCardHeight, sz.height());
    }

    const bool canFitTwoRows = (2.0 * maxCardHeight + vGap <= availHeight);
    const int targetRowCount = (N > 7 && canFitTwoRows) ? 2 : 1;

    QList<QList<int>> rows;
    if (targetRowCount == 1) {
        QList<int> r0;
        r0.reserve(N);
        for (int i = 0; i < N; ++i) r0.append(i);
        rows.append(r0);
    } else {
        int countRow0 = (N + 1) / 2;
        QList<int> r0, r1;
        r0.reserve(countRow0);
        r1.reserve(N - countRow0);
        for (int i = 0; i < countRow0; ++i) r0.append(i);
        for (int i = countRow0; i < N; ++i) r1.append(i);
        rows.append(r0);
        rows.append(r1);
    }

    const qreal totalHeight = targetRowCount * maxCardHeight + (targetRowCount - 1) * vGap;
    qreal startY = (hudPosition == 1)
        ? (screenRect.top() + margin)
        : (screenRect.bottom() - margin - totalHeight);
    if (startY < screenRect.top() + margin) {
        startY = screenRect.top() + margin;
    }

    qreal currentRowY = startY;

    for (int r = 0; r < rows.size(); ++r) {
        const QList<int> &rowIndices = rows.at(r);
        const int K = rowIndices.size();
        if (K == 0) continue;

        if (K == 1) {
            int idx = rowIndices.first();
            qreal w = pillSizes[idx].width();
            qreal h = pillSizes[idx].height();
            qreal x = screenRect.left() + (screenRect.width() - w) / 2.0;
            result[idx] = QRectF(x, currentRowY, w, h);
            currentRowY += maxCardHeight + vGap;
            continue;
        }

        qreal unstackedW = 0.0;
        for (int k = 0; k < K; ++k) {
            unstackedW += pillSizes[rowIndices[k]].width() + (k > 0 ? gap : 0.0);
        }

        if (unstackedW <= availWidth) {
            qreal rowStartX = screenRect.left() + (screenRect.width() - unstackedW) / 2.0;
            qreal curX = rowStartX;
            for (int k = 0; k < K; ++k) {
                int idx = rowIndices[k];
                result[idx] = QRectF(curX, currentRowY, pillSizes[idx].width(), pillSizes[idx].height());
                curX += pillSizes[idx].width() + gap;
            }
            currentRowY += maxCardHeight + vGap;
            continue;
        }

        // Stacking card deck
        const int activePos = rowIndices.indexOf(activePillIndex);
        if (activePos >= 0) {
            const int activeIdx = rowIndices.at(activePos);
            const qreal wA = pillSizes[activeIdx].width();
            const int L = activePos;
            const int R = K - 1 - activePos;
            const qreal clearance = qBound(8.0, gap, 20.0);

            qreal availForOthers = availWidth - wA - (L > 0 ? clearance : 0.0) - (R > 0 ? clearance : 0.0);
            if (availForOthers < (K - 1) * 35.0) {
                availForOthers = (K - 1) * 35.0;
            }

            if (L > 0 && R > 0) {
                const qreal leftSpace = availForOthers * (qreal(L) / qreal(L + R));
                const qreal rightSpace = availForOthers * (qreal(R) / qreal(L + R));
                const qreal stepLeft = leftSpace / qreal(L);
                const qreal stepRight = (R > 1) ? (rightSpace - pillSizes[rowIndices.last()].width()) / qreal(R - 1) : rightSpace;
                const qreal effStepRight = (stepRight >= 30.0) ? stepRight : (rightSpace / qreal(R));

                const qreal startX = screenRect.left() + margin;
                // 1. Left cards
                for (int k = 0; k < L; ++k) {
                    int idx = rowIndices[k];
                    result[idx] = QRectF(startX + k * stepLeft, currentRowY, pillSizes[idx].width(), pillSizes[idx].height());
                }

                // 2. Active card
                qreal activeX = startX + L * stepLeft + clearance;
                if (activeX + wA > screenRect.right() - margin) {
                    activeX = screenRect.right() - margin - wA;
                }
                result[activeIdx] = QRectF(activeX, currentRowY, wA, pillSizes[activeIdx].height());

                // 3. Right cards
                qreal rightStartX = activeX + wA + clearance;
                for (int m = 0; m < R; ++m) {
                    int idx = rowIndices[activePos + 1 + m];
                    qreal cardX = rightStartX + m * effStepRight;
                    if (cardX + pillSizes[idx].width() > screenRect.right() - margin) {
                        cardX = screenRect.right() - margin - pillSizes[idx].width();
                    }
                    result[idx] = QRectF(cardX, currentRowY, pillSizes[idx].width(), pillSizes[idx].height());
                }
            } else if (L == 0) {
                // Active card is first
                const qreal startX = screenRect.left() + margin;
                result[activeIdx] = QRectF(startX, currentRowY, wA, pillSizes[activeIdx].height());
                const qreal rightStartX = startX + wA + clearance;
                const qreal rightSpace = qMax(qreal((K - 1) * 35.0), availWidth - wA - clearance);
                const qreal stepRight = (R > 1) ? (rightSpace - pillSizes[rowIndices.last()].width()) / qreal(R - 1) : rightSpace;
                const qreal effStepRight = (stepRight >= 30.0) ? stepRight : (rightSpace / qreal(R));

                for (int m = 0; m < R; ++m) {
                    int idx = rowIndices[1 + m];
                    qreal cardX = rightStartX + m * effStepRight;
                    if (cardX + pillSizes[idx].width() > screenRect.right() - margin) {
                        cardX = screenRect.right() - margin - pillSizes[idx].width();
                    }
                    result[idx] = QRectF(cardX, currentRowY, pillSizes[idx].width(), pillSizes[idx].height());
                }
            } else {
                // Active card is last (R == 0)
                const qreal leftSpace = qMax(qreal((K - 1) * 35.0), availWidth - wA - clearance);
                const qreal stepLeft = leftSpace / qreal(L);
                const qreal startX = screenRect.left() + margin;
                for (int k = 0; k < L; ++k) {
                    int idx = rowIndices[k];
                    result[idx] = QRectF(startX + k * stepLeft, currentRowY, pillSizes[idx].width(), pillSizes[idx].height());
                }
                qreal activeX = screenRect.right() - margin - wA;
                if (activeX < startX + L * stepLeft + clearance) {
                    activeX = startX + L * stepLeft + clearance;
                }
                result[activeIdx] = QRectF(activeX, currentRowY, wA, pillSizes[activeIdx].height());
            }
        } else {
            // Uniform deck when no card is active in this row
            const qreal lastW = pillSizes[rowIndices.last()].width();
            qreal stepX = (availWidth - lastW) / qMax(1, K - 1);
            if (stepX < 30.0) {
                stepX = availWidth / qreal(K);
            }
            const qreal startX = screenRect.left() + margin;
            for (int k = 0; k < K; ++k) {
                int idx = rowIndices[k];
                result[idx] = QRectF(startX + k * stepX, currentRowY, pillSizes[idx].width(), pillSizes[idx].height());
            }
        }

        currentRowY += maxCardHeight + vGap;
    }

    return result;
}

inline QList<QRectF> computeHudPillPositions(const QList<QSizeF> &pillSizes,
                                             const QRectF &screenRect,
                                             int hudPosition = 0,
                                             qreal margin = 24.0,
                                             qreal gap = 12.0,
                                             qreal rowGap = -1.0,
                                             int dividerAfterIndex = -1,
                                             qreal dividerGap = 28.0,
                                             QList<QRectF> *outDividerRects = nullptr,
                                             int activePillIndex = -1,
                                             bool forceDeck = false)
{
    if (pillSizes.isEmpty()) {
        return {};
    }

    QList<QRectF> result;
    result.resize(pillSizes.size());

    const int clampedPos = qBound(0, hudPosition, 3);
    const qreal vGap = (rowGap >= 0.0) ? rowGap : gap;

    if (clampedPos == 0 || clampedPos == 1) {
        // Horizontal layout with row wrapping: 0 = Bottom (default), 1 = Top
        const qreal availWidth = qMax(60.0, screenRect.width() - 2.0 * margin);
        const qreal availHeight = qMax(60.0, screenRect.height() - 2.0 * margin);

        if (forceDeck) {
            return computeCardDeckPositionsHorizontal(pillSizes, screenRect, clampedPos, margin, gap, rowGap, activePillIndex);
        }

        struct Row {
            QList<int> indices;
            qreal totalWidth = 0.0;
            qreal maxHeight = 0.0;
        };

        QList<Row> rows;
        Row currentRow;

        for (int i = 0; i < pillSizes.size(); ++i) {
            const QSizeF &sz = pillSizes.at(i);
            const qreal effectiveGap = (i > 0 && i == dividerAfterIndex + 1) ? dividerGap : gap;
            const qreal neededWidth = currentRow.indices.isEmpty()
                ? sz.width()
                : (currentRow.totalWidth + effectiveGap + sz.width());

            if (neededWidth <= availWidth || currentRow.indices.isEmpty()) {
                currentRow.indices.append(i);
                currentRow.totalWidth = neededWidth;
                currentRow.maxHeight = qMax(currentRow.maxHeight, sz.height());
            } else {
                rows.append(currentRow);
                currentRow = Row();
                currentRow.indices.append(i);
                currentRow.totalWidth = sz.width();
                currentRow.maxHeight = sz.height();
            }
        }
        if (!currentRow.indices.isEmpty()) {
            rows.append(currentRow);
        }

        qreal clusterHeight = 0.0;
        for (const Row &r : rows) {
            clusterHeight += r.maxHeight;
        }
        clusterHeight += (rows.size() - 1) * vGap;

        if (clusterHeight > availHeight) {
            return computeCardDeckPositionsHorizontal(pillSizes, screenRect, clampedPos, margin, gap, rowGap, activePillIndex);
        }

        qreal rowY = 0.0;
        if (clampedPos == 1) { // Top
            rowY = screenRect.top() + margin;
        } else { // 0 = Bottom
            rowY = screenRect.bottom() - margin - clusterHeight;
            if (rowY < screenRect.top() + margin) {
                rowY = screenRect.top() + margin;
            }
        }

        for (int rIdx = 0; rIdx < rows.size(); ++rIdx) {
            const Row &r = rows.at(rIdx);
            qreal rowStartX = screenRect.left() + (screenRect.width() - r.totalWidth) / 2.0;
            if (rowStartX < screenRect.left() + margin) {
                rowStartX = screenRect.left() + margin;
            }
            qreal currentX = rowStartX;
            for (int k = 0; k < r.indices.size(); ++k) {
                int idx = r.indices.at(k);
                const QSizeF &sz = pillSizes.at(idx);
                const qreal itemY = rowY; // Top-aligned so letter badges align in a straight horizontal row
                result[idx] = QRectF(currentX, itemY, sz.width(), sz.height());
                const qreal currentGap = (idx == dividerAfterIndex) ? dividerGap : gap;
                if (idx == dividerAfterIndex && outDividerRects && (k + 1 < r.indices.size())) {
                    const qreal divBoxWidth = 14.0;
                    const qreal divX = currentX + sz.width() + (dividerGap - divBoxWidth) / 2.0;
                    const qreal divY = rowY + 3.0;
                    const qreal divH = qMax(16.0, r.maxHeight - 6.0);
                    outDividerRects->append(QRectF(divX, divY, divBoxWidth, divH));
                }
                currentX += sz.width() + currentGap;
            }
            if (outDividerRects && r.indices.contains(dividerAfterIndex) && r.indices.last() == dividerAfterIndex && (rIdx + 1 < rows.size())) {
                const qreal divBoxHeight = 14.0;
                const qreal divY = rowY + r.maxHeight + (vGap - divBoxHeight) / 2.0;
                const qreal divW = qMin(r.totalWidth, screenRect.width() - 2.0 * margin);
                const qreal divX = screenRect.left() + (screenRect.width() - divW) / 2.0;
                outDividerRects->append(QRectF(divX, divY, divW, divBoxHeight));
            }
            rowY += r.maxHeight + vGap;
        }
    } else {
        // Vertical layout with column wrapping: 2 = Left, 3 = Right
        const qreal availHeight = qMax(60.0, screenRect.height() - 2.0 * margin);
        const qreal hGap = (rowGap >= 0.0) ? rowGap : gap;

        struct Col {
            QList<int> indices;
            qreal totalHeight = 0.0;
            qreal maxWidth = 0.0;
        };

        QList<Col> cols;
        Col currentCol;

        for (int i = 0; i < pillSizes.size(); ++i) {
            const QSizeF &sz = pillSizes.at(i);
            const qreal effectiveGap = (i > 0 && i == dividerAfterIndex + 1) ? dividerGap : gap;
            const qreal neededHeight = currentCol.indices.isEmpty()
                ? sz.height()
                : (currentCol.totalHeight + effectiveGap + sz.height());

            if (neededHeight <= availHeight || currentCol.indices.isEmpty()) {
                currentCol.indices.append(i);
                currentCol.totalHeight = neededHeight;
                currentCol.maxWidth = qMax(currentCol.maxWidth, sz.width());
            } else {
                cols.append(currentCol);
                currentCol = Col();
                currentCol.indices.append(i);
                currentCol.totalHeight = sz.height();
                currentCol.maxWidth = sz.width();
            }
        }
        if (!currentCol.indices.isEmpty()) {
            cols.append(currentCol);
        }

        qreal clusterWidth = 0.0;
        for (const Col &c : cols) {
            clusterWidth += c.maxWidth;
        }
        clusterWidth += (cols.size() - 1) * hGap;

        qreal colX = 0.0;
        if (clampedPos == 2) { // Left
            colX = screenRect.left() + margin;
        } else { // 3 = Right
            colX = screenRect.right() - margin - clusterWidth;
            if (colX < screenRect.left() + margin) {
                colX = screenRect.left() + margin;
            }
        }

        for (int cIdx = 0; cIdx < cols.size(); ++cIdx) {
            const Col &c = cols.at(cIdx);
            qreal colStartY = screenRect.top() + (screenRect.height() - c.totalHeight) / 2.0;
            if (colStartY < screenRect.top() + margin) {
                colStartY = screenRect.top() + margin;
            }
            qreal currentY = colStartY;
            for (int k = 0; k < c.indices.size(); ++k) {
                int idx = c.indices.at(k);
                const QSizeF &sz = pillSizes.at(idx);
                const qreal itemX = colX; // Left-aligned so letter badges align in a straight vertical column
                result[idx] = QRectF(itemX, currentY, sz.width(), sz.height());
                const qreal currentGap = (idx == dividerAfterIndex) ? dividerGap : gap;
                if (idx == dividerAfterIndex && outDividerRects && (k + 1 < c.indices.size())) {
                    const qreal divBoxHeight = 14.0;
                    const qreal divY = currentY + sz.height() + (dividerGap - divBoxHeight) / 2.0;
                    const qreal divX = colX + 4.0;
                    const qreal divW = qMax(16.0, c.maxWidth - 8.0);
                    outDividerRects->append(QRectF(divX, divY, divW, divBoxHeight));
                }
                currentY += sz.height() + currentGap;
            }
            if (outDividerRects && c.indices.contains(dividerAfterIndex) && c.indices.last() == dividerAfterIndex && (cIdx + 1 < cols.size())) {
                const qreal divBoxWidth = 14.0;
                const qreal divX = colX + c.maxWidth + (hGap - divBoxWidth) / 2.0;
                const qreal divH = qMin(c.totalHeight, screenRect.height() - 2.0 * margin);
                const qreal divY = screenRect.top() + (screenRect.height() - divH) / 2.0;
                outDividerRects->append(QRectF(divX, divY, divBoxWidth, divH));
            }
            colX += c.maxWidth + hGap;
        }
    }

    return result;
}

inline QImage renderGroupContainerFrame(const QSizeF &size,
                                        const QChar &groupLetter,
                                        const QColor &groupColor,
                                        const QString &groupTitle,
                                        int windowCount,
                                        qreal scale,
                                        int cornerRadius = 8,
                                        qreal borderWidth = 2.0,
                                        int fontSize = 0,
                                        bool tabAtBottom = false)
{
    const int w = qRound(size.width() * scale);
    const int h = qRound(size.height() * scale);
    if (w <= 0 || h <= 0) {
        return QImage();
    }

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal r = cornerRadius * scale;
    const qreal bw = qMax(1.0, borderWidth * scale);

    const int effFontSize = (fontSize > 0) ? qRound(fontSize * scale) : qMax(9, qRound(11 * scale));
    const int badgeH = qMax(qRound(22 * scale), effFontSize + qRound(10 * scale));
    const int tabHalfH = badgeH / 2;

    const QRectF rect(bw / 2.0, tabAtBottom ? (bw / 2.0) : (tabHalfH + bw / 2.0),
                     w - bw, h - tabHalfH - bw);

    // Subtle container background tint
    QColor fillCol = groupColor.isValid() ? groupColor : QColor(52, 152, 219);
    fillCol.setAlpha(26);
    p.setBrush(fillCol);

    // Border in group color
    QColor borderCol = groupColor.isValid() ? groupColor : QColor(52, 152, 219);
    borderCol.setAlpha(175);
    QPen pen(borderCol, bw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.drawRoundedRect(rect, r, r);

    // Group badge tab
    if (!groupLetter.isNull() && groupLetter.toLatin1() != 0) {
        const int badgePad = qRound(7 * scale);

        QFont font(QStringLiteral("sans-serif"));
        font.setPixelSize(effFontSize);
        font.setBold(true);
        p.setFont(font);
        QFontMetrics fm(font);

        QString countStr = (windowCount > 1) ? QStringLiteral(" (%1)").arg(windowCount) : QString();
        QString titleStr = groupTitle.trimmed();
        if (titleStr.isEmpty()) {
            titleStr = QStringLiteral("Grupa");
        }
        QString tabText = titleStr + countStr;

        const int letterW = qMax(badgeH, fm.horizontalAdvance(QString(groupLetter)) + qRound(8 * scale));
        const int textW = fm.horizontalAdvance(tabText);
        const int totalTabW = letterW + (textW > 0 ? (badgePad + textW + badgePad) : 0);

        const qreal tabY = tabAtBottom ? (rect.bottom() - tabHalfH) : (rect.top() - tabHalfH);
        const QRectF tabRect(rect.left() + qRound(10 * scale), tabY, totalTabW, badgeH);

        // Tab background
        p.setPen(Qt::NoPen);
        QColor tabBg = groupColor.isValid() ? groupColor : QColor(52, 152, 219);
        tabBg.setAlpha(235);
        p.setBrush(tabBg);
        p.drawRoundedRect(tabRect, badgeH / 2.0, badgeH / 2.0);

        // Draw letter
        const QColor textCol = contrastingTextColor(tabBg);
        p.setPen(textCol);
        const QRectF letRect(tabRect.left(), tabRect.top(), letterW, badgeH);
        p.drawText(letRect, Qt::AlignCenter, QString(groupLetter));

        // Draw tab text
        if (textW > 0) {
            const QRectF txtRect(tabRect.left() + letterW, tabRect.top(), textW + badgePad, badgeH);
            QFont subFont = font;
            subFont.setBold(false);
            p.setFont(subFont);
            p.drawText(txtRect, Qt::AlignVCenter | Qt::AlignLeft, tabText);
        }
    }

    p.end();
    return img;
}

inline QImage renderHudActionHintBar(qreal scale, bool isSubLeap = false, int activeView = 0, const QString &customViewName = QString(), const QColor &customViewColor = QColor(), bool isStashMode = false, bool isSuperJump = false, bool isAudioFilter = false, bool isSearchMode = false, qreal maxAllowedWidth = 0.0, int hintsFontSize = 0, const LeapKTheme::Theme &theme = LeapKTheme::Theme(), bool isTilingPresets = false, bool isCloseMode = false, bool isPinMode = false, int candidateCount = 0, bool isCrossWsAction = false, bool isPinWsSelection = false, bool isSendMode = false, const QString &leaderLabel = QStringLiteral("Meta"), const QString &secondaryModLabel = QStringLiteral("Alt"))
{
    Q_UNUSED(customViewName);
    Q_UNUSED(customViewColor);
    Q_UNUSED(activeView);
    const QString effLeader = leaderLabel.isEmpty() ? QStringLiteral("Meta") : leaderLabel;
    const QString effSecondary = secondaryModLabel.isEmpty() ? QStringLiteral("Alt") : secondaryModLabel;

    struct Segment {
        QString key;
        QString label;
        QColor keyColor;
    };

    QList<Segment> segments;
    if (isSendMode) {
        segments = {
            {QStringLiteral(", / ."), QStringLiteral("Select Target WS"), QColor(52, 152, 219)},
            {QStringLiteral("Enter"), QStringLiteral("Confirm Move"), QColor(46, 204, 113)},
            {QStringLiteral("Esc / ⌫"), QStringLiteral("Cancel"), QColor(149, 165, 166)}
        };
    } else if (isPinWsSelection) {
        segments = {
            {QStringLiteral("A / 0"), QStringLiteral("All Workspaces"), QColor(245, 166, 35)},
            {QStringLiteral("1..N"), QStringLiteral("Select Workspace"), QColor(52, 152, 219)},
            {QStringLiteral("U"), QStringLiteral("Unpin"), QColor(231, 76, 60)},
            {QStringLiteral("Esc / ⌫"), QStringLiteral("Cancel"), QColor(149, 165, 166)}
        };
    } else if (isCrossWsAction) {
        segments = {
            {QStringLiteral("Enter / J / 1"), QStringLiteral("Jump to Workspace"), QColor(46, 204, 113)},
            {QStringLiteral("M / 2"), QStringLiteral("Move to Current"), QColor(52, 152, 219)},
            {QStringLiteral("P / 3"), QStringLiteral("Pin / Both"), QColor(245, 166, 35)},
            {QStringLiteral("Esc / ⌫"), QStringLiteral("Cancel / Back"), QColor(149, 165, 166)}
        };
    } else if (isCloseMode) {
        segments = {
            {candidateCount == 1 ? QStringLiteral("Enter / Key") : QStringLiteral("Key"), QStringLiteral("Close window"), QColor(231, 76, 60)},
            {QStringLiteral("%1+A").arg(effLeader), QStringLiteral("All WS + Stash"), QColor(0, 195, 255)},
            {QStringLiteral("%1+Q / ␣ / ⌫").arg(effLeader), QStringLiteral("Exit Close Mode"), QColor(149, 165, 166)},
            {QStringLiteral("Esc / Ctrl+C"), QStringLiteral("Close HUD"), QColor(231, 76, 60)}
        };
    } else if (isPinMode) {
        segments = {
            {candidateCount == 1 ? QStringLiteral("Enter / Key") : QStringLiteral("Key"), QStringLiteral("Toggle pin state"), QColor(245, 166, 35)},
            {QStringLiteral("%1+A").arg(effLeader), QStringLiteral("All WS + Stash"), QColor(0, 195, 255)},
            {QStringLiteral("%1+P / ␣ / ⌫").arg(effLeader), QStringLiteral("Exit Pin Mode"), QColor(149, 165, 166)},
            {QStringLiteral("Esc / Ctrl+C"), QStringLiteral("Close HUD"), QColor(231, 76, 60)}
        };
    } else if (isTilingPresets) {
        segments = {
            {QStringLiteral("Key"), QStringLiteral("Select preset"), QColor(52, 152, 219)},
            {QStringLiteral("Ctrl+S"), QStringLiteral("Save current"), QColor(46, 204, 113)},
            {QStringLiteral("Ctrl+E"), QStringLiteral("KDE Editor"), QColor(241, 196, 15)},
            {QStringLiteral("Shift+Key"), QStringLiteral("Delete layout"), QColor(231, 76, 60)},
            {QStringLiteral("X"), QStringLiteral("Float / Turn off"), QColor(231, 76, 60)},
            {QStringLiteral("␣ / ⌫"), QStringLiteral("Back"), QColor(149, 165, 166)},
            {QStringLiteral("Esc / Ctrl+C"), QStringLiteral("Close HUD"), QColor(231, 76, 60)}
        };
    } else if (isSearchMode) {
        segments = {
            {QStringLiteral("Enter"), QStringLiteral("Jump"), QColor(0, 195, 255)},
            {QStringLiteral("2x Enter"), QStringLiteral("Pull to Current"), QColor(46, 204, 113)},
            {QStringLiteral("3x Enter"), QStringLiteral("Send to..."), QColor(0, 195, 255)},
            {QStringLiteral("Hold Enter"), QStringLiteral("Pin / Unpin"), QColor(245, 166, 35)},
            {QStringLiteral("Tab / ↑↓←→"), QStringLiteral("Select window"), QColor(52, 152, 219)},
            {QStringLiteral("%1+Enter").arg(effSecondary), QStringLiteral("Pull here"), QColor(46, 204, 113)},
            {QStringLiteral("Ctrl+Enter"), QStringLiteral("Pin"), QColor(245, 166, 35)},
            {QStringLiteral("Ctrl+Tab / %1+S").arg(effSecondary), QStringLiteral("Scope"), QColor(241, 196, 15)},
            {QStringLiteral("Esc"), QStringLiteral("Close"), QColor(231, 76, 60)}
        };
    } else if (isAudioFilter) {
        segments = {
            {candidateCount == 1 ? QStringLiteral("Enter / Key") : QStringLiteral("Key"), QStringLiteral("Jump to audio window"), candidateCount == 1 ? QColor(46, 204, 113) : QColor(255, 107, 107)},
            {QStringLiteral("?"), QStringLiteral("Hints"), QColor(241, 196, 15)},
            {QStringLiteral("%1+Key").arg(effSecondary), QStringLiteral("Pin / Pull / Drop"), QColor(241, 196, 15)},
            {QStringLiteral("Shift+Key"), QStringLiteral("Close"), QColor(231, 76, 60)},
            {QStringLiteral("␣ / ⌫"), QStringLiteral("Back"), QColor(149, 165, 166)},
            {QStringLiteral("Esc / Ctrl+C"), QStringLiteral("Close HUD"), QColor(231, 76, 60)}
        };
    } else if (isSuperJump) {
        segments = {
            {candidateCount == 1 ? QStringLiteral("Enter / Key") : QStringLiteral("Key"), QStringLiteral("Jump"), candidateCount == 1 ? QColor(46, 204, 113) : QColor(0, 195, 255)},
            {QStringLiteral("2x Key"), QStringLiteral("Pull to Current"), QColor(46, 204, 113)},
            {QStringLiteral("3x Key"), QStringLiteral("Send to..."), QColor(0, 195, 255)},
            {QStringLiteral("Hold Key"), QStringLiteral("Pin / Unpin"), QColor(245, 166, 35)},
            {QStringLiteral("?"), QStringLiteral("Hints"), QColor(241, 196, 15)},
            {QStringLiteral("%1+Key").arg(effSecondary), QStringLiteral("Pull / Drop here"), QColor(241, 196, 15)},
            {QStringLiteral("Shift+Key"), QStringLiteral("Close"), QColor(231, 76, 60)},
            {QStringLiteral("Ctrl+Key"), QStringLiteral("Stash"), QColor(46, 204, 113)},
            {QStringLiteral("< / >"), QStringLiteral("Badges"), QColor(52, 152, 219)},
            {QStringLiteral("␣ / ⌫"), QStringLiteral("Back"), QColor(149, 165, 166)},
            {QStringLiteral("Esc / Ctrl+C"), QStringLiteral("Close HUD"), QColor(231, 76, 60)}
        };
    } else if (isStashMode) {
        segments = {
            {candidateCount == 1 ? QStringLiteral("Enter / Key") : QStringLiteral("Key"), QStringLiteral("Add to workspace"), candidateCount == 1 ? QColor(46, 204, 113) : QColor(46, 204, 113)},
            {QStringLiteral("?"), QStringLiteral("Hints"), QColor(241, 196, 15)},
            {QStringLiteral("Ctrl+Key"), QStringLiteral("Add to stash"), QColor(46, 204, 113)},
            {QStringLiteral("< / >"), QStringLiteral("Badges"), QColor(52, 152, 219)},
            {QStringLiteral(", / ."), QStringLiteral("Switch workspace"), QColor(52, 152, 219)},
            {QStringLiteral("Shift+Key"), QStringLiteral("Close"), QColor(231, 76, 60)},
            {QStringLiteral("␣ / ⌫"), QStringLiteral("Back"), QColor(149, 165, 166)},
            {QStringLiteral("Esc / Ctrl+C"), QStringLiteral("Close HUD"), QColor(231, 76, 60)}
        };
    } else if (isSubLeap) {
        segments = {
            {candidateCount == 1 ? QStringLiteral("Enter / Key") : QStringLiteral("Key"), QStringLiteral("Jump"), candidateCount == 1 ? QColor(46, 204, 113) : QColor(52, 152, 219)},
            {QStringLiteral("2x Key"), QStringLiteral("Pull to Current"), QColor(46, 204, 113)},
            {QStringLiteral("3x Key"), QStringLiteral("Send to..."), QColor(0, 195, 255)},
            {QStringLiteral("Hold Key"), QStringLiteral("Pin / Unpin"), QColor(245, 166, 35)},
            {QStringLiteral("?"), QStringLiteral("Hints"), QColor(241, 196, 15)},
            {QStringLiteral("%1+Key").arg(effSecondary), QStringLiteral("Pin / Pull / Drop"), QColor(241, 196, 15)},
            {QStringLiteral("< / >"), QStringLiteral("Badges"), QColor(52, 152, 219)},
            {QStringLiteral("Shift+Key"), QStringLiteral("Close"), QColor(231, 76, 60)},
            {QStringLiteral("Ctrl+Key"), QStringLiteral("Stash"), QColor(46, 204, 113)},
            {QStringLiteral("␣ / ⌫"), QStringLiteral("Back"), QColor(149, 165, 166)},
            {QStringLiteral("Esc / Ctrl+C"), QStringLiteral("Close HUD"), QColor(231, 76, 60)}
        };
    } else {
        segments = {
            {candidateCount == 1 ? QStringLiteral("Enter / Key") : QStringLiteral("Key"), QStringLiteral("Jump"), candidateCount == 1 ? QColor(46, 204, 113) : QColor(52, 152, 219)},
            {QStringLiteral("2x Key"), QStringLiteral("Pull to Current"), QColor(46, 204, 113)},
            {QStringLiteral("3x Key"), QStringLiteral("Send to..."), QColor(0, 195, 255)},
            {QStringLiteral("Hold Key"), QStringLiteral("Pin / Unpin"), QColor(245, 166, 35)},
            {QStringLiteral("Hold %1+␣").arg(effLeader), QStringLiteral("Traverse recent"), QColor(46, 204, 113)},
            {QStringLiteral("/"), QStringLiteral("Search"), QColor(0, 195, 255)},
            {QStringLiteral("?"), QStringLiteral("Hints"), QColor(241, 196, 15)},
            {QStringLiteral("%1+Key").arg(effSecondary), QStringLiteral("Pin / Pull / Drop"), QColor(241, 196, 15)},
            {QStringLiteral("Shift+Key"), QStringLiteral("Close"), QColor(231, 76, 60)},
            {QStringLiteral("Ctrl+Key"), QStringLiteral("Stash"), QColor(46, 204, 113)},
            {QStringLiteral("Tab"), QStringLiteral("Group"), QColor(155, 89, 182)},
            {QStringLiteral("Hold %1").arg(effLeader), QStringLiteral("Switch mode"), QColor(0, 195, 255)},
            {QStringLiteral("< / >"), QStringLiteral("Badges"), QColor(52, 152, 219)},
            {QStringLiteral(", / ."), QStringLiteral("Switch"), QColor(52, 152, 219)},
            {QStringLiteral("Esc / ⌫"), QStringLiteral("Close"), QColor(231, 76, 60)}
        };
    }

    const qreal maxW = (maxAllowedWidth > 0.0) ? maxAllowedWidth : (1050.0 * scale);

    const int effFontSize = (hintsFontSize > 0) ? qRound(hintsFontSize * scale) : qMax(9, qRound(11.5 * scale));
    QFont keyFont(QStringLiteral("sans-serif"));
    keyFont.setPixelSize(effFontSize);
    keyFont.setBold(true);
    QFontMetrics fmKey(keyFont);

    QFont lblFont(QStringLiteral("sans-serif"));
    const int effLblSize = (hintsFontSize > 0) ? qMax(8, qRound((hintsFontSize - 0.5) * scale)) : qMax(9, qRound(11.0 * scale));
    lblFont.setPixelSize(effLblSize);
    lblFont.setBold(false);
    QFontMetrics fmLbl(lblFont);

    const int itemGap = qMax(qRound(6 * scale), qRound(effFontSize * 0.55));
    const bool isBracket = (theme.hintsBar.keycapStyle == QStringLiteral("bracket"));
    auto formatKey = [&](const QString &k) {
        return isBracket ? QStringLiteral("[%1]").arg(k) : k;
    };
    const QString sepStr = theme.hintsBar.separator.isEmpty() ? QStringLiteral("•") : theme.hintsBar.separator;
    const int bulletW = itemGap + fmLbl.horizontalAdvance(sepStr) + itemGap;

    const int lineH = qMax(fmKey.height(), fmLbl.height()) + qRound(2 * scale);
    const int padY = qMax(qRound(10 * scale), qRound(effFontSize * 0.65));
    const int lineSpacing = qMax(qRound(5 * scale), qRound(effFontSize * 0.38));

    const QString &containerShape = theme.hudContainer.shape;
    const int chamferPx = (containerShape == QStringLiteral("chamfered"))
        ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
        : 0;
    const int crPx = (theme.hudContainer.cornerRadius > 0)
        ? qRound(theme.hudContainer.cornerRadius * scale)
        : qRound(12 * scale);

    auto computePadXForHeight = [&](int height, bool isPill) -> int {
        int px = qMax(qRound(20 * scale), qRound(effFontSize * 1.3));
        if (isPill) {
            px = qMax(px, qRound(height * 0.48) + qRound(8 * scale));
        } else if (containerShape == QStringLiteral("chamfered")) {
            px = qMax(px, chamferPx + qRound(12 * scale));
        } else if (containerShape == QStringLiteral("sharp")) {
            px = qMax(px, qRound(14 * scale));
        } else {
            px = qMax(px, crPx + qRound(10 * scale));
        }
        return px;
    };

    int padX = computePadXForHeight(lineH + 2 * padY, containerShape == QStringLiteral("pill"));
    const int maxContentW = qMax(qRound(250 * scale), qRound(maxW - 2 * padX));

    // Group segments into lines based on maxContentW
    QList<QList<Segment>> lines;
    QList<Segment> curLine;
    int curLineWidth = 0;

    for (const auto &s : segments) {
        const QString kText = formatKey(s.key);
        const int segW = fmKey.horizontalAdvance(kText) + qRound(4 * scale) + fmLbl.horizontalAdvance(s.label);
        const int neededW = (curLine.isEmpty() ? 0 : bulletW) + segW;
        if (!curLine.isEmpty() && curLineWidth + neededW > maxContentW) {
            lines.append(curLine);
            curLine.clear();
            curLineWidth = 0;
        }
        curLine.append(s);
        curLineWidth += (curLine.size() == 1 ? segW : neededW);
    }
    if (!curLine.isEmpty()) {
        lines.append(curLine);
    }
    if (lines.isEmpty()) {
        return QImage();
    }

    const int h = lines.size() * lineH + (lines.size() - 1) * lineSpacing + 2 * padY;
    const bool isPill = (containerShape == QStringLiteral("pill") || lines.size() == 1);
    padX = computePadXForHeight(h, isPill);

    // Determine total width and each line's width
    int maxLineContentW = 0;
    QList<int> lineContentWidths;
    lineContentWidths.reserve(lines.size());
    for (const auto &line : lines) {
        int lW = 0;
        for (int i = 0; i < line.size(); ++i) {
            const auto &s = line.at(i);
            const QString kText = formatKey(s.key);
            const int segW = fmKey.horizontalAdvance(kText) + qRound(4 * scale) + fmLbl.horizontalAdvance(s.label);
            lW += segW;
            if (i < line.size() - 1) {
                lW += bulletW;
            }
        }
        lineContentWidths.append(lW);
        maxLineContentW = qMax(maxLineContentW, lW);
    }

    const int w = maxLineContentW + 2 * padX;

    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.2) * scale);
    const qreal bm = qMax(0.5 * scale, bw / 2.0);
    const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
    const qreal radius = (containerShape == QStringLiteral("sharp"))
        ? 0.0
        : (isPill
            ? (rect.height() / 2.0)
            : ((theme.hudContainer.cornerRadius > 0)
                ? (theme.hudContainer.cornerRadius * scale)
                : qRound(12 * scale)));

    // Background container using theme
    const QColor borderC = theme.resolveColor(theme.hudContainer.borderColor, QColor(255, 255, 255, 42));
    const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 25, 235));
    p.setPen(QPen(borderC, bw));
    p.setBrush(bgC);
    drawThemedShape(p, rect, containerShape, radius, chamferPx);

    const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
    const QColor defaultLabelCol = isLightBg ? QColor(76, 86, 106) : QColor(215, 220, 225);
    const QColor sepCol = isLightBg ? QColor(76, 86, 106, 140) : QColor(255, 255, 255, 60);

    for (int lineIdx = 0; lineIdx < lines.size(); ++lineIdx) {
        const auto &line = lines.at(lineIdx);
        const int lW = lineContentWidths.at(lineIdx);
        qreal curX = (w - lW) / 2.0;
        const qreal lineCenterY = padY + lineIdx * (lineH + lineSpacing) + lineH / 2.0;
        const qreal baselineY = lineCenterY + (fmKey.ascent() - fmKey.descent()) / 2.0;

        for (int i = 0; i < line.size(); ++i) {
            const auto &s = line.at(i);
            const QString kText = formatKey(s.key);

            // Draw key
            p.setFont(keyFont);
            QColor effKeyColor = s.keyColor;
            if (isLightBg && contrastRatio(bgC, effKeyColor) < 3.0) {
                effKeyColor = theme.resolveColor(theme.hintsBar.keyColor, QColor(46, 52, 64));
            }
            p.setPen(effKeyColor);
            p.drawText(QPointF(curX, baselineY), kText);
            curX += fmKey.horizontalAdvance(kText) + qRound(4 * scale);

            // Draw label
            p.setFont(lblFont);
            p.setPen(theme.resolveColor(theme.hintsBar.labelColor, defaultLabelCol));
            p.drawText(QPointF(curX, baselineY), s.label);
            curX += fmLbl.horizontalAdvance(s.label);

            // Draw separator
            if (i < line.size() - 1) {
                curX += itemGap;
                p.setPen(sepCol);
                p.drawText(QPointF(curX, baselineY), sepStr);
                curX += fmLbl.horizontalAdvance(sepStr) + itemGap;
            }
        }
    }

    p.end();
    return img;
}

inline bool isNavGraphicIcon(const QString &spec)
{
    if (spec.isEmpty()) {
        return false;
    }
    const QString trimmed = spec.trimmed();
    return trimmed.startsWith(QLatin1String("<svg"), Qt::CaseInsensitive)
        || trimmed.startsWith(QLatin1String("<?xml"), Qt::CaseInsensitive)
        || trimmed.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive)
        || trimmed.endsWith(QLatin1String(".png"), Qt::CaseInsensitive)
        || trimmed.startsWith(QLatin1String("theme:"), Qt::CaseInsensitive)
        || trimmed.startsWith(QLatin1String("system:"), Qt::CaseInsensitive)
        || trimmed.startsWith(QLatin1String("qicon:"), Qt::CaseInsensitive)
        || trimmed.startsWith(QLatin1String(":/"))
        || (trimmed.startsWith(QLatin1Char('/')) && (trimmed.endsWith(QLatin1String(".svg")) || trimmed.endsWith(QLatin1String(".png"))));
}

inline void renderNavGraphicIcon(QPainter &p, const QRectF &rect, const QString &spec)
{
    const QString trimmed = spec.trimmed();
    if (trimmed.startsWith(QLatin1String("<svg"), Qt::CaseInsensitive)
        || trimmed.startsWith(QLatin1String("<?xml"), Qt::CaseInsensitive)) {
        QSvgRenderer renderer(trimmed.toUtf8());
        if (renderer.isValid()) {
            renderer.render(&p, rect);
            return;
        }
    } else if (trimmed.startsWith(QLatin1String("theme:")) || trimmed.startsWith(QLatin1String("system:")) || trimmed.startsWith(QLatin1String("qicon:"))) {
        const int colonIdx = trimmed.indexOf(QLatin1Char(':'));
        const QString iconName = trimmed.mid(colonIdx + 1).trimmed();
        QIcon ic = QIcon::fromTheme(iconName);
        if (!ic.isNull()) {
            ic.paint(&p, rect.toRect());
            return;
        }
    } else if (trimmed.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive)) {
        QSvgRenderer renderer(trimmed);
        if (renderer.isValid()) {
            renderer.render(&p, rect);
            return;
        }
    }
    QIcon ic(trimmed);
    if (!ic.isNull()) {
        ic.paint(&p, rect.toRect());
    }
}

struct HudModeHeaderView {
    QString name;
    QColor color;
    int windowCount = 0;
    bool isActive = false;
    bool isPlayingAudio = false;
    QString icon;
    bool isOrigin = false;

    HudModeHeaderView() = default;
    HudModeHeaderView(const QString &n, const QColor &c, int wc = 0, bool active = false, bool audio = false, const QString &ic = QString(), bool origin = false)
        : name(n), color(c), windowCount(wc), isActive(active), isPlayingAudio(audio), icon(ic), isOrigin(origin) {}
};

inline QImage renderHudModeHeader(qreal scale,
                                  bool isSubLeap,
                                  const QString &subLeapTitle,
                                  const QColor &subLeapColor,
                                  int subLeapCount,
                                  const QList<HudModeHeaderView> &views,
                                  int stashCount = -1,
                                  bool isStashMode = false,
                                  const QString &targetWorkspaceName = QString(),
                                  bool isSuperJump = false,
                                  bool isAudioMode = false,
                                  int audioCount = 0,
                                  bool isSearchMode = false,
                                  const QString &searchQuery = QString(),
                                  int searchScope = 1,
                                  int searchCount = 0,
                                  int hudSize = 44,
                                  int navFontSize = 0,
                                  const LeapKTheme::Theme &theme = LeapKTheme::Theme(),
                                  QRectF *outCloseButtonLocalRect = nullptr,
                                  bool isTilingPresets = false,
                                  int tilingPresetsCount = 0,
                                  QList<QRectF> *outTabLocalRects = nullptr,
                                  bool isCloseMode = false,
                                  bool isPinMode = false,
                                  const QString &leaderLabel = QStringLiteral("Meta"),
                                  const QString &secondaryModLabel = QStringLiteral("Alt"))
{
    Q_UNUSED(tilingPresetsCount);
    const QString effLeader = leaderLabel.isEmpty() ? QStringLiteral("Meta") : leaderLabel;
    const QString effSecondary = secondaryModLabel.isEmpty() ? QStringLiteral("Alt") : secondaryModLabel;
    if (outCloseButtonLocalRect) {
        *outCloseButtonLocalRect = QRectF();
    }
    if (outTabLocalRects) {
        outTabLocalRects->clear();
    }
    const int baseHeaderH = (navFontSize > 0)
        ? qMax(32, qRound(navFontSize * 2.8))
        : qBound(32, qRound(hudSize * 0.88), 64);

    if (isCloseMode) {
        const QString leftText = isSuperJump
            ? QStringLiteral("✕ CLOSE MODE [ALL WS + STASH]: Pick window letter to close")
            : QStringLiteral("✕ CLOSE MODE: Pick window letter to close (batch close)");
        const QString rightText = QStringLiteral("%1+A : Scope  •  %1+Q / Space / Esc : Exit").arg(effLeader);

        QFont titleFont(QStringLiteral("sans-serif"));
        titleFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        titleFont.setBold(true);
        QFontMetrics fmTitle(titleFont);

        QFont keyFont(QStringLiteral("sans-serif"));
        keyFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.5) * scale)) : qMax(9, qRound(11.5 * scale)));
        keyFont.setBold(true);
        QFontMetrics fmKey(keyFont);

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);

        const int padY = qRound(6 * scale);
        const int gap = qRound(16 * scale);
        const int h = qMax(qRound(baseHeaderH * scale), qMax(fmTitle.height(), fmKey.height()) + 2 * padY);
        const int padX = qMax(qRound(18 * scale), qRound(h * 0.44));

        const int w = padX + fmTitle.horizontalAdvance(leftText) + gap + fmKey.horizontalAdvance(rightText) + gap + closePillW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent(231, 76, 60); // Vibrant Close Red
        const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(26, 16, 18, 245));
        const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
        p.setPen(QPen(accent, bw));
        p.setBrush(bgC);
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        const qreal baselineY = (h - (fmTitle.ascent() - fmTitle.descent())) / 2.0 + fmTitle.ascent();
        p.setFont(titleFont);
        p.setPen(isLightBg ? QColor(46, 52, 64) : QColor(255, 255, 255));
        p.drawText(QPointF(padX, baselineY), leftText);

        const qreal closeX = w - padX - closePillW;
        p.setFont(keyFont);
        p.setPen(accent);
        const qreal keyX = closeX - gap - fmKey.horizontalAdvance(rightText);
        p.drawText(QPointF(keyX, baselineY), rightText);

        const int closeBtnH = qMax(qRound(20 * scale), fmClose.height() + qRound(4 * scale));
        const QRectF closeRect(closeX, (h - closeBtnH) / 2.0, closePillW, closeBtnH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeBtnH / 2.0, qRound(4 * scale));

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (isPinMode) {
        const QString leftText = isSuperJump
            ? QStringLiteral("📌 PIN MODE [ALL WS + STASH]: Pick window letter to pin / unpin")
            : QStringLiteral("📌 PIN MODE: Pick window letter to pin / unpin across workspaces");
        const QString rightText = QStringLiteral("%1+A : Scope  •  %1+P / Space / Esc : Exit").arg(effLeader);

        QFont titleFont(QStringLiteral("sans-serif"));
        titleFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        titleFont.setBold(true);
        QFontMetrics fmTitle(titleFont);

        QFont keyFont(QStringLiteral("sans-serif"));
        keyFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.5) * scale)) : qMax(9, qRound(11.5 * scale)));
        keyFont.setBold(true);
        QFontMetrics fmKey(keyFont);

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);

        const int padY = qRound(6 * scale);
        const int gap = qRound(16 * scale);
        const int h = qMax(qRound(baseHeaderH * scale), qMax(fmTitle.height(), fmKey.height()) + 2 * padY);
        const int padX = qMax(qRound(18 * scale), qRound(h * 0.44));

        const int w = padX + fmTitle.horizontalAdvance(leftText) + gap + fmKey.horizontalAdvance(rightText) + gap + closePillW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent(245, 166, 35); // Amber Pin Gold
        const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(24, 20, 14, 245));
        const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
        p.setPen(QPen(accent, bw));
        p.setBrush(bgC);
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        const qreal baselineY = (h - (fmTitle.ascent() - fmTitle.descent())) / 2.0 + fmTitle.ascent();
        p.setFont(titleFont);
        p.setPen(isLightBg ? QColor(46, 52, 64) : QColor(255, 255, 255));
        p.drawText(QPointF(padX, baselineY), leftText);

        const qreal closeX = w - padX - closePillW;
        p.setFont(keyFont);
        p.setPen(accent);
        const qreal keyX = closeX - gap - fmKey.horizontalAdvance(rightText);
        p.drawText(QPointF(keyX, baselineY), rightText);

        const int closeBtnH = qMax(qRound(20 * scale), fmClose.height() + qRound(4 * scale));
        const QRectF closeRect(closeX, (h - closeBtnH) / 2.0, closePillW, closeBtnH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeBtnH / 2.0, qRound(4 * scale));

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (isSearchMode) {
        const QString placeholder = QStringLiteral("Type to search windows...");
        const QString qText = searchQuery.isEmpty() ? placeholder : searchQuery;

        QFont queryFont(QStringLiteral("sans-serif"));
        queryFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        queryFont.setBold(true);
        QFontMetrics fmQuery(queryFont);

        QFont scopeFont(QStringLiteral("sans-serif"));
        scopeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 2.0) * scale)) : qMax(9, qRound(10.5 * scale)));
        scopeFont.setBold(true);
        QFontMetrics fmScope(scopeFont);

        QFont countFont(QStringLiteral("sans-serif"));
        countFont.setPixelSize((navFontSize > 0) ? qMax(8, qRound((navFontSize - 2.5) * scale)) : qMax(8, qRound(10.0 * scale)));
        QFontMetrics fmCount(countFont);

        const QString scopeNames[] = {
            theme.hudNav.standardIcon.isEmpty() ? QStringLiteral("Current WS") : (theme.hudNav.standardIcon + QStringLiteral(" Current WS")),
            theme.hudNav.allIcon.isEmpty() ? QStringLiteral("All") : (theme.hudNav.allIcon + QStringLiteral(" All")),
            theme.hudNav.stashIcon.isEmpty() ? QStringLiteral("All + Stash") : (theme.hudNav.stashIcon + QStringLiteral(" All + Stash"))
        };

        const QString countText = QStringLiteral("%1 matches").arg(searchCount);
        const QString tabHint = QStringLiteral("Tab ↹");

        const int padY = qRound(6 * scale);
        const int gap = qRound(10 * scale);

        int scopesW = 0;
        int scopePillWs[3];
        for (int i = 0; i < 3; ++i) {
            scopePillWs[i] = fmScope.horizontalAdvance(scopeNames[i]) + qRound(14 * scale);
            scopesW += scopePillWs[i] + qRound(4 * scale);
        }
        scopesW += fmScope.horizontalAdvance(tabHint) + qRound(8 * scale);

        const int minQueryW = qRound(200 * scale);
        const int queryW = qMax(minQueryW, fmQuery.horizontalAdvance(qText) + qRound(16 * scale));
        const int countW = fmCount.horizontalAdvance(countText) + qRound(10 * scale);

        const QString promptIcon = theme.searchHeader.promptPrefix.isEmpty() ? QStringLiteral("🔍") : theme.searchHeader.promptPrefix;
        const int searchIconW = qMax(qRound(18 * scale), fmQuery.horizontalAdvance(promptIcon));
        const int h = qMax(qRound(baseHeaderH * scale), fmQuery.height() + 2 * padY);
        const int padX = qMax(qRound(16 * scale), qRound(h * 0.44));

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);
        const int closeSectionW = gap + closePillW;

        const int w = padX + searchIconW + qRound(8 * scale) + queryW + countW + gap + scopesW + closeSectionW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent = theme.resolveColor(QStringLiteral("$accentColor"), QColor(52, 152, 219));
        p.setPen(QPen(accent, bw));
        p.setBrush(theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 28, 245)));
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        qreal currentX = padX;
        const qreal baselineY = (h - (fmQuery.ascent() - fmQuery.descent())) / 2.0 + fmQuery.ascent();

        // 1. Search Icon / Prompt
        p.setFont(queryFont);
        p.setPen(accent);
        p.drawText(QPointF(currentX, baselineY), promptIcon);
        currentX += searchIconW + qRound(8 * scale);

        // 2. Query Text
        if (searchQuery.isEmpty()) {
            p.setPen(QColor(150, 155, 170, 160));
            p.drawText(QPointF(currentX, baselineY), placeholder);
        } else {
            p.setPen(QColor(255, 255, 255));
            p.drawText(QPointF(currentX, baselineY), searchQuery);
            // Blinking cursor
            const qint64 msecs = QDateTime::currentMSecsSinceEpoch();
            if ((msecs / 500) % 2 == 0) {
                const qreal cursorX = currentX + fmQuery.horizontalAdvance(searchQuery) + 2.0 * scale;
                const qreal cursorH = qMax(qreal(fmQuery.height()), 14.0 * scale);
                const qreal cursorY = (h - cursorH) / 2.0;
                p.setPen(QPen(accent, 2.0 * scale));
                p.drawLine(QPointF(cursorX, cursorY), QPointF(cursorX, cursorY + cursorH));
            }
        }
        currentX += queryW;

        // 3. Count Pill
        p.setFont(countFont);
        p.setPen(QColor(160, 170, 185, 200));
        p.drawText(QPointF(currentX, baselineY), countText);
        currentX += countW + gap;

        // 4. Scope Pills
        p.setFont(scopeFont);
        const qreal pillH = qMax(qRound(20 * scale), fmScope.height() + qRound(4 * scale));
        const qreal pillY = (h - pillH) / 2.0;

        for (int i = 0; i < 3; ++i) {
            const bool isActive = (searchScope == i);
            const int pW = scopePillWs[i];
            const QRectF pRect(currentX, pillY, pW, pillH);
            const qreal pRadius = pillH / 2.0;

            if (isActive) {
                QColor scopeColor = (i == 0) ? QColor(52, 152, 219) : (i == 1 ? QColor(155, 89, 182) : QColor(46, 204, 113));
                p.setPen(Qt::NoPen);
                p.setBrush(scopeColor);
                p.drawRoundedRect(pRect, pRadius, pRadius);

                p.setPen(QColor(255, 255, 255));
            } else {
                p.setPen(QPen(QColor(100, 110, 125, 120), 1.0 * scale));
                p.setBrush(QColor(30, 35, 45, 140));
                p.drawRoundedRect(pRect, pRadius, pRadius);

                p.setPen(QColor(160, 170, 185));
            }

            p.drawText(pRect, Qt::AlignCenter, scopeNames[i]);
            currentX += pW + qRound(4 * scale);
        }

        // 5. Tab Hint
        p.setPen(QColor(120, 130, 145, 180));
        p.drawText(QPointF(currentX + 2.0 * scale, baselineY), tabHint);
        currentX += fmScope.horizontalAdvance(tabHint) + gap;

        // 6. Close Button [✕ Esc]
        const QRectF closeRect(currentX, pillY, closePillW, pillH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        p.drawRoundedRect(closeRect, pillH / 2.0, pillH / 2.0);

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (isAudioMode) {
        const QString leftText = QStringLiteral("🎵 AUDIO: %1 playing windows  •  Press target letter").arg(audioCount);
        const QString rightText = QStringLiteral("%1+U / Esc : Back").arg(effLeader);

        QFont titleFont(QStringLiteral("sans-serif"));
        titleFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        titleFont.setBold(true);
        QFontMetrics fmTitle(titleFont);

        QFont keyFont(QStringLiteral("sans-serif"));
        keyFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.5) * scale)) : qMax(9, qRound(11.5 * scale)));
        keyFont.setBold(true);
        QFontMetrics fmKey(keyFont);

        const int padY = qRound(6 * scale);
        const int gap = qRound(16 * scale);
        const int h = qMax(qRound(baseHeaderH * scale), qMax(fmTitle.height(), fmKey.height()) + 2 * padY);
        const int padX = qMax(qRound(18 * scale), qRound(h * 0.44));

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);

        const int w = padX + fmTitle.horizontalAdvance(leftText) + gap + fmKey.horizontalAdvance(rightText) + gap + closePillW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent = theme.resolveColor(QStringLiteral("$audioColor"), QColor(241, 196, 15));
        const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 26, 245));
        const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
        p.setPen(QPen(accent, bw));
        p.setBrush(bgC);
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        const qreal baselineY = (h - (fmTitle.ascent() - fmTitle.descent())) / 2.0 + fmTitle.ascent();
        p.setFont(titleFont);
        p.setPen(isLightBg ? QColor(46, 52, 64) : QColor(255, 255, 255));
        p.drawText(QPointF(padX, baselineY), leftText);

        const qreal closeX = w - padX - closePillW;
        p.setFont(keyFont);
        p.setPen(accent);
        const qreal keyX = closeX - gap - fmKey.horizontalAdvance(rightText);
        p.drawText(QPointF(keyX, baselineY), rightText);

        const int closeBtnH = qMax(qRound(20 * scale), fmClose.height() + qRound(4 * scale));
        const QRectF closeRect(closeX, (h - closeBtnH) / 2.0, closePillW, closeBtnH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeBtnH / 2.0, qRound(4 * scale));

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (isSuperJump) {
        const QString leftText = QStringLiteral("⚡ GLOBAL SCOPE: Pick any window to jump • %1+Key to pull into [%2]").arg(effSecondary, !targetWorkspaceName.isEmpty() ? targetWorkspaceName : QStringLiteral("Workspace"));
        const QString rightText = QStringLiteral("Backspace : Back");

        QFont titleFont(QStringLiteral("sans-serif"));
        titleFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        titleFont.setBold(true);
        QFontMetrics fmTitle(titleFont);

        QFont keyFont(QStringLiteral("sans-serif"));
        keyFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.5) * scale)) : qMax(9, qRound(11.5 * scale)));
        keyFont.setBold(true);
        QFontMetrics fmKey(keyFont);

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);

        const int padY = qRound(6 * scale);
        const int gap = qRound(16 * scale);
        const int h = qMax(qRound(baseHeaderH * scale), qMax(fmTitle.height(), fmKey.height()) + 2 * padY);
        const int padX = qMax(qRound(18 * scale), qRound(h * 0.44));

        const int w = padX + fmTitle.horizontalAdvance(leftText) + gap + fmKey.horizontalAdvance(rightText) + gap + closePillW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent = theme.resolveColor(QStringLiteral("$accentColor"), QColor(0, 195, 255));
        const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(14, 22, 28, 245));
        const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
        p.setPen(QPen(accent, bw));
        p.setBrush(bgC);
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        const qreal baselineY = (h - (fmTitle.ascent() - fmTitle.descent())) / 2.0 + fmTitle.ascent();
        p.setFont(titleFont);
        p.setPen(isLightBg ? QColor(46, 52, 64) : QColor(255, 255, 255));
        p.drawText(QPointF(padX, baselineY), leftText);

        const qreal closeX = w - padX - closePillW;
        p.setFont(keyFont);
        p.setPen(accent);
        const qreal keyX = closeX - gap - fmKey.horizontalAdvance(rightText);
        p.drawText(QPointF(keyX, baselineY), rightText);

        const int closeBtnH = qMax(qRound(20 * scale), fmClose.height() + qRound(4 * scale));
        const QRectF closeRect(closeX, (h - closeBtnH) / 2.0, closePillW, closeBtnH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeBtnH / 2.0, qRound(4 * scale));

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (isSubLeap) {
        const QString leftText = QStringLiteral("🗂 GROUP DISAMBIGUATION: %1 (%2 windows)  •  Press target letter").arg(subLeapTitle).arg(subLeapCount);
        const QString rightText = QStringLiteral("Backspace : Back");

        QFont titleFont(QStringLiteral("sans-serif"));
        titleFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        titleFont.setBold(true);
        QFontMetrics fmTitle(titleFont);

        QFont keyFont(QStringLiteral("sans-serif"));
        keyFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.5) * scale)) : qMax(9, qRound(11.5 * scale)));
        keyFont.setBold(true);
        QFontMetrics fmKey(keyFont);

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);

        const int padY = qRound(6 * scale);
        const int gap = qRound(16 * scale);
        const int h = qMax(qRound(baseHeaderH * scale), qMax(fmTitle.height(), fmKey.height()) + 2 * padY);
        const int padX = qMax(qRound(18 * scale), qRound(h * 0.44));

        const int w = padX + fmTitle.horizontalAdvance(leftText) + gap + fmKey.horizontalAdvance(rightText) + gap + closePillW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent = subLeapColor.isValid() ? subLeapColor : theme.resolveColor(QStringLiteral("$accentColor"), QColor(155, 89, 182));
        const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 26, 245));
        const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
        p.setPen(QPen(accent, bw));
        p.setBrush(bgC);
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        const qreal baselineY = (h - (fmTitle.ascent() - fmTitle.descent())) / 2.0 + fmTitle.ascent();
        p.setFont(titleFont);
        p.setPen(isLightBg ? QColor(46, 52, 64) : QColor(255, 255, 255));
        p.drawText(QPointF(padX, baselineY), leftText);

        const qreal closeX = w - padX - closePillW;
        p.setFont(keyFont);
        p.setPen(QColor(231, 76, 60));
        const qreal keyX = closeX - gap - fmKey.horizontalAdvance(rightText);
        p.drawText(QPointF(keyX, baselineY), rightText);

        const int closeBtnH = qMax(qRound(20 * scale), fmClose.height() + qRound(4 * scale));
        const QRectF closeRect(closeX, (h - closeBtnH) / 2.0, closePillW, closeBtnH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeBtnH / 2.0, qRound(4 * scale));

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (isTilingPresets) {
        const QString leftText = QStringLiteral("▤ TILING: Select [A–Z] • [K] KDE Custom • [Ctrl+S] Save • [Ctrl+E] KDE Editor • [Shift+Key] Delete • [X] Float");
        const QString rightText = QStringLiteral("%1+T / Esc : Back").arg(effLeader);

        QFont titleFont(QStringLiteral("sans-serif"));
        titleFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        titleFont.setBold(true);
        QFontMetrics fmTitle(titleFont);

        QFont keyFont(QStringLiteral("sans-serif"));
        keyFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.5) * scale)) : qMax(9, qRound(11.5 * scale)));
        keyFont.setBold(true);
        QFontMetrics fmKey(keyFont);

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);

        const int padY = qRound(6 * scale);
        const int gap = qRound(16 * scale);
        const int h = qMax(qRound(baseHeaderH * scale), qMax(fmTitle.height(), fmKey.height()) + 2 * padY);
        const int padX = qMax(qRound(18 * scale), qRound(h * 0.44));

        const int w = padX + fmTitle.horizontalAdvance(leftText) + gap + fmKey.horizontalAdvance(rightText) + gap + closePillW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent = theme.resolveColor(QStringLiteral("$tilingColor"), QColor(52, 152, 219));
        const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 26, 245));
        const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
        p.setPen(QPen(accent, bw));
        p.setBrush(bgC);
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        const qreal baselineY = (h - (fmTitle.ascent() - fmTitle.descent())) / 2.0 + fmTitle.ascent();
        p.setFont(titleFont);
        p.setPen(isLightBg ? QColor(46, 52, 64) : QColor(255, 255, 255));
        p.drawText(QPointF(padX, baselineY), leftText);

        const qreal closeX = w - padX - closePillW;
        p.setFont(keyFont);
        p.setPen(accent);
        const qreal keyX = closeX - gap - fmKey.horizontalAdvance(rightText);
        p.drawText(QPointF(keyX, baselineY), rightText);

        const int closeBtnH = qMax(qRound(20 * scale), fmClose.height() + qRound(4 * scale));
        const QRectF closeRect(closeX, (h - closeBtnH) / 2.0, closePillW, closeBtnH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeBtnH / 2.0, qRound(4 * scale));

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (isStashMode) {
        const QString stashPrefix = theme.hudNav.stashIcon.isEmpty()
            ? QStringLiteral("STASH")
            : (theme.hudNav.stashIcon + QStringLiteral(" STASH"));
        const QString leftText = QStringLiteral("%1: Pick a window to add to [%2]").arg(stashPrefix, !targetWorkspaceName.isEmpty() ? targetWorkspaceName : QStringLiteral("Workspace"));
        const QString rightText = QStringLiteral(", / . : Switch workspace  •  Backspace : Back");

        QFont titleFont(QStringLiteral("sans-serif"));
        titleFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(13.0 * scale)));
        titleFont.setBold(true);
        QFontMetrics fmTitle(titleFont);

        QFont keyFont(QStringLiteral("sans-serif"));
        keyFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.5) * scale)) : qMax(9, qRound(11.5 * scale)));
        keyFont.setBold(true);
        QFontMetrics fmKey(keyFont);

        const QString closeText = QStringLiteral("✕ Esc");
        QFont closeFont(QStringLiteral("sans-serif"));
        closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.0 * scale)));
        closeFont.setBold(true);
        QFontMetrics fmClose(closeFont);
        const int closeTextW = fmClose.horizontalAdvance(closeText);
        const int closePillW = closeTextW + qRound(16 * scale);

        const int padY = qRound(6 * scale);
        const int gap = qRound(16 * scale);
        const int h = qMax(qRound(baseHeaderH * scale), qMax(fmTitle.height(), fmKey.height()) + 2 * padY);
        const int padX = qMax(qRound(18 * scale), qRound(h * 0.44));

        const int w = padX + fmTitle.horizontalAdvance(leftText) + gap + fmKey.horizontalAdvance(rightText) + gap + closePillW + padX;

        QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::TextAntialiasing, true);

        const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.8) * scale);
        const qreal bm = qMax(0.5 * scale, bw / 2.0);
        const QRectF rect(bm, bm, w - 2 * bm, h - 2 * bm);
        const qreal radius = (theme.hudContainer.shape == QStringLiteral("sharp"))
            ? 0.0
            : (rect.height() / 2.0);
        const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
            ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
            : 0;

        const QColor accent(46, 204, 113); // Emerald Green
        const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(14, 24, 18, 245));
        const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
        p.setPen(QPen(accent, bw));
        p.setBrush(bgC);
        drawThemedShape(p, rect, theme.hudContainer.shape, radius, chamferPx);

        const qreal baselineY = (h - (fmTitle.ascent() - fmTitle.descent())) / 2.0 + fmTitle.ascent();
        p.setFont(titleFont);
        p.setPen(isLightBg ? QColor(46, 52, 64) : QColor(255, 255, 255));
        p.drawText(QPointF(padX, baselineY), leftText);

        const qreal closeX = w - padX - closePillW;
        p.setFont(keyFont);
        p.setPen(QColor(46, 204, 113));
        const qreal keyX = closeX - gap - fmKey.horizontalAdvance(rightText);
        p.drawText(QPointF(keyX, baselineY), rightText);

        const int closeBtnH = qMax(qRound(20 * scale), fmClose.height() + qRound(4 * scale));
        const QRectF closeRect(closeX, (h - closeBtnH) / 2.0, closePillW, closeBtnH);
        p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
        p.setBrush(QColor(231, 76, 60, 35));
        drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeBtnH / 2.0, qRound(4 * scale));

        p.setFont(closeFont);
        p.setPen(QColor(255, 110, 100));
        p.drawText(closeRect, Qt::AlignCenter, closeText);

        if (outCloseButtonLocalRect) {
            *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
        }

        p.end();
        return img;
    }

    if (views.isEmpty()) {
        return QImage();
    }

    const QString navLeft = theme.hudNav.arrowLeft.isEmpty() ? QStringLiteral("◂ ,") : theme.hudNav.arrowLeft;
    const QString navRight = theme.hudNav.arrowRight.isEmpty() ? QStringLiteral(". ▸") : theme.hudNav.arrowRight;

    QFont navFont(QStringLiteral("sans-serif"));
    navFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.5 * scale)));
    navFont.setBold(true);
    QFontMetrics fmNav(navFont);

    QFont activeFont(QStringLiteral("sans-serif"));
    activeFont.setPixelSize((navFontSize > 0) ? qRound(navFontSize * scale) : qMax(10, qRound(12.5 * scale)));
    activeFont.setBold(true);
    QFontMetrics fmActive(activeFont);

    QFont inactiveFont(QStringLiteral("sans-serif"));
    inactiveFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 0.5) * scale)) : qMax(9, qRound(12.0 * scale)));
    inactiveFont.setBold(false);
    QFontMetrics fmInactive(inactiveFont);

    const int padY = qRound(5 * scale);
    const int tabPadX = qRound(10 * scale);
    const int tabGap = qRound(6 * scale);
    const int navGap = qRound(10 * scale);

    const int headerH = qMax(qRound(baseHeaderH * scale), qMax(fmActive.height(), fmInactive.height()) + 2 * padY + qRound(6 * scale));
    const int tabH = headerH - 2 * padY;
    const int padX = qMax(qRound(14 * scale), qRound(headerH * 0.36));

    const qreal headerAudioScale = qBound(0.7, theme.hudCard.audioIndicatorScale > 0.0 ? theme.hudCard.audioIndicatorScale : 1.0, 3.0);
    const qreal headerIconScale = qBound(0.6, theme.hudNav.iconScale > 0.0 ? theme.hudNav.iconScale : 1.0, 2.5);

    auto extractIconAndCleanName = [&](const QString &fullName, const QString &explicitIcon, int tabIndex, int totalTabs) -> QPair<QString, QString> {
        if (!explicitIcon.isEmpty()) {
            return {explicitIcon, fullName};
        }
        if (fullName.startsWith(QStringLiteral("💻 "))) {
            return {theme.hudNav.standardIcon, fullName.mid(3)};
        }
        if (fullName.startsWith(QStringLiteral("📁 "))) {
            return {theme.hudNav.workspaceIcon, fullName.mid(3)};
        }
        if (fullName.startsWith(QStringLiteral("🌐 "))) {
            return {theme.hudNav.allIcon, fullName.mid(3)};
        }
        if (fullName.startsWith(QStringLiteral("📦 "))) {
            return {theme.hudNav.stashIcon, fullName.mid(3)};
        }
        if (tabIndex == 0) {
            return {theme.hudNav.standardIcon, fullName};
        }
        if (totalTabs > 1 && tabIndex == totalTabs - 1) {
            return {theme.hudNav.allIcon, fullName};
        }
        return {theme.hudNav.workspaceIcon, fullName};
    };

    struct TabRenderInfo {
        QString text;
        QString icon;
        bool isGraphicIcon;
        int iconDim;
        int iconGap;
        int width;
        bool isActive;
        QColor color;
        bool isPlayingAudio;
        bool isOrigin;
    };

    QList<TabRenderInfo> tabInfos;
    tabInfos.reserve(views.size());

    int allTabsW = 0;
    for (int i = 0; i < views.size(); ++i) {
        const auto &v = views.at(i);
        const auto pair = extractIconAndCleanName(v.name, v.icon, i, views.size());
        const QString tabIcon = pair.first;
        const QString cleanName = pair.second;
        const bool isGraphic = isNavGraphicIcon(tabIcon);

        QString displayText;
        int graphicDim = 0;
        int graphicGap = 0;

        if (isGraphic) {
            displayText = QStringLiteral("%1 (%2)").arg(cleanName).arg(v.windowCount);
            graphicDim = qRound(15.0 * scale * headerIconScale);
            graphicGap = qRound(6.0 * scale);
        } else {
            if (!tabIcon.isEmpty()) {
                displayText = QStringLiteral("%1 %2 (%3)").arg(tabIcon, cleanName).arg(v.windowCount);
            } else {
                displayText = QStringLiteral("%1 (%2)").arg(cleanName).arg(v.windowCount);
            }
        }

        const int speakerExtra = v.isPlayingAudio ? qRound(22.0 * scale * headerAudioScale) : 0;
        const int graphicExtra = isGraphic ? (graphicDim + graphicGap) : 0;
        const int rawTextW = v.isActive ? fmActive.horizontalAdvance(displayText) : fmInactive.horizontalAdvance(displayText);
        const int tabW = graphicExtra + rawTextW + speakerExtra + 2 * tabPadX;

        tabInfos.append({displayText, tabIcon, isGraphic, graphicDim, graphicGap, tabW, v.isActive, v.color, v.isPlayingAudio, v.isOrigin});
        allTabsW += tabW;
    }
    allTabsW += (views.size() - 1) * tabGap;

    const int navLeftW = fmNav.horizontalAdvance(navLeft);
    const int navRightW = fmNav.horizontalAdvance(navRight);

    // Stash Drawer pill on the right (separated from workspaces)
    const QString stashIcon = theme.hudNav.stashIcon;
    const bool isStashGraphic = isNavGraphicIcon(stashIcon);
    const QString stashLabel = theme.hudNav.stashText.isEmpty() ? QStringLiteral("Stash") : theme.hudNav.stashText;
    QFont stashFont(QStringLiteral("sans-serif"));
    stashFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.5 * scale)));
    stashFont.setBold(true);
    QFontMetrics fmStash(stashFont);

    QString stashDisplayText;
    int stashGraphicDim = 0;
    int stashGraphicGap = 0;
    if (isStashGraphic) {
        stashDisplayText = QStringLiteral("%1 (%2) • %3+S").arg(stashLabel).arg(qMax(0, stashCount)).arg(effLeader);
        stashGraphicDim = qRound(15.0 * scale * headerIconScale);
        stashGraphicGap = qRound(6.0 * scale);
    } else {
        if (!stashIcon.isEmpty()) {
            stashDisplayText = QStringLiteral("%1 %2 (%3) • %4+S").arg(stashIcon, stashLabel).arg(qMax(0, stashCount)).arg(effLeader);
        } else {
            stashDisplayText = QStringLiteral("%1 (%2) • %3+S").arg(stashLabel).arg(qMax(0, stashCount)).arg(effLeader);
        }
    }
    const int stashTextW = fmStash.horizontalAdvance(stashDisplayText);
    const int stashGraphicExtra = isStashGraphic ? (stashGraphicDim + stashGraphicGap) : 0;
    const int stashPillW = stashGraphicExtra + stashTextW + 2 * tabPadX;

    const int stashSectionW = (stashCount >= 0) ? (navGap + qRound(1 * scale) + navGap + stashPillW) : 0;

    // Close Button pill [✕ Esc]
    const QString closeText = QStringLiteral("✕ Esc");
    QFont closeFont(QStringLiteral("sans-serif"));
    closeFont.setPixelSize((navFontSize > 0) ? qMax(9, qRound((navFontSize - 1.0) * scale)) : qMax(9, qRound(11.5 * scale)));
    closeFont.setBold(true);
    QFontMetrics fmClose(closeFont);

    const int closeTextW = fmClose.horizontalAdvance(closeText);
    const int closePillW = closeTextW + 2 * tabPadX;
    const int closeSectionW = navGap + qRound(1 * scale) + navGap + closePillW;

    const int totalW = padX + navLeftW + navGap + allTabsW + navGap + navRightW + stashSectionW + closeSectionW + padX;

    QImage img(totalW, headerH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    // Outer background container using theme
    const qreal bw = qMax(1.0, (theme.hudContainer.borderWidth > 0.0 ? theme.hudContainer.borderWidth : 1.0) * scale);
    const qreal bm = qMax(0.5 * scale, bw / 2.0);
    const QRectF outerRect(bm, bm, totalW - 2 * bm, headerH - 2 * bm);
    const qreal outerRadius = (theme.hudContainer.shape == QStringLiteral("sharp"))
        ? 0.0
        : (outerRect.height() / 2.0);
    const int chamferPx = (theme.hudContainer.shape == QStringLiteral("chamfered"))
        ? theme.resolveInt(QString::number(theme.hudContainer.chamferSize), 8) * scale
        : 0;

    const QColor borderC = theme.resolveColor(theme.hudContainer.borderColor, QColor(255, 255, 255, 38));
    const QColor bgC = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(14, 18, 24, 242));
    const bool isLightBg = (perceivedLuminance(bgC) > 0.53);
    p.setPen(QPen(borderC, bw));
    p.setBrush(bgC);
    drawThemedShape(p, outerRect, theme.hudContainer.shape, outerRadius, chamferPx);

    // Navigation Left ◂ [,]
    p.setFont(navFont);
    p.setPen(QColor(230, 126, 34));
    const qreal navLeftY = (headerH - fmNav.height()) / 2.0 + fmNav.ascent();
    p.drawText(QPointF(padX, navLeftY), navLeft);

    // Shape attributes for tabs
    const qreal tabRadius = (theme.hudNav.tabShape == QStringLiteral("sharp"))
        ? 0.0
        : (tabH / 2.0);
    const int tabChamferPx = (theme.hudNav.tabShape == QStringLiteral("chamfered"))
        ? qMax(2, qRound(theme.hudNav.tabChamferSize * scale))
        : 0;

    // Draw tabs
    qreal curX = padX + navLeftW + navGap;
    const qreal tabY = padY;

    for (const auto &tab : tabInfos) {
        const QRectF tabRect(curX, tabY, tab.width, tabH);
        if (outTabLocalRects) {
            outTabLocalRects->append(QRectF(tabRect.x() / scale, tabRect.y() / scale, tabRect.width() / scale, tabRect.height() / scale));
        }

        const QColor col = tab.color.isValid() ? tab.color : (tab.isActive ? QColor(52, 152, 219) : QColor());
        if (tab.isActive) {
            const QColor activeCol = col.isValid() ? col : QColor(52, 152, 219);
            p.setPen(QPen(activeCol, 1.8 * scale));
            p.setBrush(QColor(activeCol.red(), activeCol.green(), activeCol.blue(), isLightBg ? 55 : 65));
            drawThemedShape(p, tabRect, theme.hudNav.tabShape, tabRadius, tabChamferPx);
        } else if (tab.isOrigin) {
            // Origin workspace tab during Move / Send Mode: prominent amber dashed outline
            const QColor originBorder(245, 166, 35);
            QPen originPen(originBorder, 1.8 * scale, Qt::DashLine);
            p.setPen(originPen);
            p.setBrush(QColor(originBorder.red(), originBorder.green(), originBorder.blue(), isLightBg ? 40 : 50));
            drawThemedShape(p, tabRect, theme.hudNav.tabShape, tabRadius, tabChamferPx);
        } else {
            if (col.isValid()) {
                // Inactive workspace: colored background with chosen workspace color, no prominent border
                p.setPen(QPen(QColor(col.red(), col.green(), col.blue(), isLightBg ? 25 : 35), 1.0 * scale));
                p.setBrush(QColor(col.red(), col.green(), col.blue(), isLightBg ? 28 : 38));
            } else {
                p.setPen(QPen(isLightBg ? QColor(0, 0, 0, 35) : QColor(255, 255, 255, 24), 1.0 * scale));
                p.setBrush(isLightBg ? QColor(0, 0, 0, 15) : QColor(255, 255, 255, 12));
            }
            drawThemedShape(p, tabRect, theme.hudNav.tabShape, tabRadius, tabChamferPx);
        }

        const QFont &font = tab.isActive ? activeFont : inactiveFont;
        const QFontMetrics &fm = tab.isActive ? fmActive : fmInactive;
        const int rawTextW = fm.horizontalAdvance(tab.text);
        const int speakerIconDim = tab.isPlayingAudio ? qRound(16.0 * scale * headerAudioScale) : 0;
        const int speakerGap = tab.isPlayingAudio ? qRound(5.0 * scale) : 0;
        const int graphicExtra = tab.isGraphicIcon ? (tab.iconDim + tab.iconGap) : 0;
        const int totalContentW = graphicExtra + rawTextW + (tab.isPlayingAudio ? (speakerGap + speakerIconDim) : 0);
        qreal contentX = tabRect.left() + (tabRect.width() - totalContentW) / 2.0;

        if (tab.isGraphicIcon) {
            const qreal iconY = tabRect.top() + (tabRect.height() - tab.iconDim) / 2.0;
            const QRectF iconRect(contentX, iconY, tab.iconDim, tab.iconDim);
            renderNavGraphicIcon(p, iconRect, tab.icon);
            contentX += tab.iconDim + tab.iconGap;
        }

        const qreal baselineY = tabRect.top() + (tabRect.height() - fm.height()) / 2.0 + fm.ascent();
        p.setFont(font);
        QColor textPen;
        if (tab.isActive) {
            textPen = isLightBg ? QColor(20, 25, 35) : QColor(255, 255, 255);
        } else if (tab.isOrigin) {
            textPen = isLightBg ? QColor(190, 110, 10) : QColor(255, 205, 110);
        } else if (col.isValid()) {
            textPen = isLightBg ? QColor(35, 42, 54) : QColor(225, 230, 240);
        } else {
            textPen = isLightBg ? QColor(76, 86, 106) : QColor(190, 195, 205, 175);
        }
        p.setPen(textPen);
        p.drawText(QPointF(contentX, baselineY), tab.text);
        contentX += rawTextW;

        if (tab.isPlayingAudio) {
            const QRectF speakerRect(contentX + speakerGap,
                                     tabRect.top() + (tabRect.height() - speakerIconDim) / 2.0,
                                     speakerIconDim, speakerIconDim);
            const QColor tabBg = tab.isActive
                ? (tab.color.isValid() ? tab.color : QColor(52, 152, 219))
                : (tab.color.isValid() ? tab.color : (isLightBg ? QColor(230, 235, 242) : QColor(25, 30, 38)));
            const QColor themeAudio = theme.resolveColor(theme.hudCard.audioIndicatorColor, QColor(241, 196, 15));
            const QColor speakerDefault = tab.isActive ? (isLightBg ? QColor(20, 25, 35) : QColor(255, 255, 255)) : themeAudio;
            drawAudioIndicator(p, speakerRect, theme.hudCard.audioIndicatorStyle, speakerDefault, tabBg);
        }

        curX += tab.width + tabGap;
    }

    // Navigation Right [.] ▸
    p.setFont(navFont);
    p.setPen(QColor(230, 126, 34));
    const qreal navRightX = curX - tabGap + navGap;
    p.drawText(QPointF(navRightX, navLeftY), navRight);

    // Stash drawer pill separated on the right
    qreal afterRightX = navRightX + navRightW;
    if (stashCount >= 0) {
        const qreal sepX = navRightX + navRightW + navGap;
        p.setPen(QPen(QColor(255, 255, 255, 38), 1.0 * scale));
        p.drawLine(QPointF(sepX, padY + 3.0 * scale), QPointF(sepX, headerH - padY - 3.0 * scale));

        const qreal stashX = sepX + navGap;
        const QRectF stashRect(stashX, tabY, stashPillW, tabH);
        const qreal stashRadius = (theme.hudNav.tabShape == QStringLiteral("sharp")) ? 0.0 : (tabH / 2.0);
        const int stashChamferPx = (theme.hudNav.tabShape == QStringLiteral("chamfered")) ? qMax(2, qRound(theme.hudNav.tabChamferSize * scale)) : 0;

        p.setPen(QPen(QColor(46, 204, 113, 150), 1.2 * scale));
        p.setBrush(QColor(46, 204, 113, 30));
        drawThemedShape(p, stashRect, theme.hudNav.tabShape, stashRadius, stashChamferPx);

        qreal stashContentX = stashRect.left() + (stashRect.width() - (stashGraphicExtra + stashTextW)) / 2.0;
        if (isStashGraphic) {
            const qreal iconY = stashRect.top() + (stashRect.height() - stashGraphicDim) / 2.0;
            const QRectF iconRect(stashContentX, iconY, stashGraphicDim, stashGraphicDim);
            renderNavGraphicIcon(p, iconRect, stashIcon);
            stashContentX += stashGraphicDim + stashGraphicGap;
        }
        const qreal stashBaselineY = stashRect.top() + (stashRect.height() - fmStash.height()) / 2.0 + fmStash.ascent();
        p.setFont(stashFont);
        p.setPen(QColor(46, 204, 113));
        p.drawText(QPointF(stashContentX, stashBaselineY), stashDisplayText);

        afterRightX = stashX + stashPillW;
    }

    // Close button pill separated on the far right
    const qreal closeSepX = afterRightX + navGap;
    p.setPen(QPen(QColor(255, 255, 255, 38), 1.0 * scale));
    p.drawLine(QPointF(closeSepX, padY + 3.0 * scale), QPointF(closeSepX, headerH - padY - 3.0 * scale));

    const qreal closeX = closeSepX + qRound(1 * scale) + navGap;
    const QRectF closeRect(closeX, tabY, closePillW, tabH);
    const qreal closeRadius = (theme.hudNav.tabShape == QStringLiteral("sharp")) ? 0.0 : (tabH / 2.0);
    const int closeChamferPx = (theme.hudNav.tabShape == QStringLiteral("chamfered")) ? qMax(2, qRound(theme.hudNav.tabChamferSize * scale)) : 0;

    p.setPen(QPen(QColor(231, 76, 60, 180), 1.2 * scale));
    p.setBrush(QColor(231, 76, 60, 35));
    drawThemedShape(p, closeRect, theme.hudNav.tabShape, closeRadius, closeChamferPx);

    p.setFont(closeFont);
    p.setPen(isLightBg ? QColor(192, 57, 43) : QColor(255, 110, 100));
    p.drawText(closeRect, Qt::AlignCenter, closeText);

    if (outCloseButtonLocalRect) {
        *outCloseButtonLocalRect = QRectF(closeRect.x() / scale, closeRect.y() / scale, closeRect.width() / scale, closeRect.height() / scale);
    }

    p.end();
    return img;
}

inline QImage renderHudMetaOverlayImage(qreal scale,
                                        const LeapKTheme::Theme &theme,
                                        bool isSuperJump,
                                        bool isCloseMode,
                                        bool isStashMode,
                                        bool isPinMode,
                                        bool isAudioMode,
                                        bool isTilingPresets = false,
                                        bool isTraverseRecent = false,
                                        int thumbnailMode = 0,
                                        bool isNerdStats = false,
                                        bool isSpatialKeyboard = false,
                                        const QString &leaderLabel = QStringLiteral("Meta"))
{
    const QString effLeader = leaderLabel.isEmpty() ? QStringLiteral("Meta") : leaderLabel;
    struct CheatItem {
        QString key;
        QString name;
        QString desc;
        bool isActive;
        QColor activeColor;
        QString customStatus;
    };

    QString thumbStatus = QStringLiteral("DEFAULT");
    if (thumbnailMode == 1) {
        thumbStatus = QStringLiteral("ZOOMED");
    } else if (thumbnailMode == 2) {
        thumbStatus = QStringLiteral("OFF");
    }
    const bool isThumbActive = (thumbnailMode == 1);

    const QList<CheatItem> items = {
        {QStringLiteral("Space / Shift+Space"), QStringLiteral("Traverse Recent"), QStringLiteral("Cycle recent windows (Alt+Tab style), Enter to confirm or hold %1+Space").arg(effLeader), isTraverseRecent, QColor(46, 204, 113), QString()},
        {QStringLiteral("%1+A").arg(effLeader), QStringLiteral("Global Scope"), QStringLiteral("Global Scope (All Workspaces + Stash)"), isSuperJump, QColor(0, 195, 255), QString()},
        {QStringLiteral("%1+S").arg(effLeader), QStringLiteral("Stash Mode"), QStringLiteral("Drawer for stashing / un-stashing windows"), isStashMode, QColor(46, 204, 113), QString()},
        {QStringLiteral("%1+Q").arg(effLeader), QStringLiteral("Close Mode"), QStringLiteral("Batch close windows with red badges"), isCloseMode, QColor(231, 76, 60), QString()},
        {QStringLiteral("%1+U").arg(effLeader), QStringLiteral("Audio Mode"), QStringLiteral("Filter windows actively playing sound"), isAudioMode, QColor(241, 196, 15), QString()},
        {QStringLiteral("%1+P").arg(effLeader), QStringLiteral("Pinning Mode"), QStringLiteral("Pin or unpin windows across workspaces"), isPinMode, QColor(245, 166, 35), QString()},
        {QStringLiteral("%1+Z").arg(effLeader), QStringLiteral("Thumbnails Mode"), QStringLiteral("Cycle HUD thumbnail size (Default -> Zoomed -> Off)"), isThumbActive, QColor(168, 85, 247), thumbStatus},
        {QStringLiteral("%1+L").arg(effLeader), QStringLiteral("Spatial Keyboard"), QStringLiteral("Toggle spatial keyboard and laser targets on/off"), isSpatialKeyboard, QColor(0, 229, 255), isSpatialKeyboard ? QStringLiteral("ON") : QStringLiteral("OFF")},
        {QStringLiteral("%1+D").arg(effLeader), QStringLiteral("Nerd Stats"), QStringLiteral("Toggle HUD power, CPU, and latency diagnostics (average)"), isNerdStats, QColor(0, 235, 255), QString()},
        {QStringLiteral("%1+T").arg(effLeader), QStringLiteral("Tiling Presets"), QStringLiteral("Choose tiling layout preset or slot edit"), isTilingPresets, QColor(52, 152, 219), QString()},
        {QStringLiteral("%1+W").arg(effLeader), QStringLiteral("Workspace Manager"), QStringLiteral("Create, rename, reorder and delete workspaces"), false, QColor(41, 128, 185), QString()},
        {QStringLiteral("%1+M").arg(effLeader), QStringLiteral("Markers Manager"), QStringLiteral("Assign custom colors and labels to windows"), false, QColor(155, 89, 182), QString()}
    };

    QFont titleFont(QStringLiteral("sans-serif"));
    titleFont.setPixelSize(qMax(11, qRound(13.0 * scale)));
    titleFont.setBold(true);
    QFontMetrics fmTitle(titleFont);

    QFont keyFont(QStringLiteral("monospace"));
    keyFont.setPixelSize(qMax(10, qRound(11.5 * scale)));
    keyFont.setBold(true);
    QFontMetrics fmKey(keyFont);

    QFont nameFont(QStringLiteral("sans-serif"));
    nameFont.setPixelSize(qMax(10, qRound(11.5 * scale)));
    nameFont.setBold(true);
    QFontMetrics fmName(nameFont);

    QFont descFont(QStringLiteral("sans-serif"));
    descFont.setPixelSize(qMax(9, qRound(10.5 * scale)));
    descFont.setBold(false);
    QFontMetrics fmDesc(descFont);

    QFont statusFont(QStringLiteral("sans-serif"));
    statusFont.setPixelSize(qMax(8, qRound(9.5 * scale)));
    statusFont.setBold(true);
    QFontMetrics fmStatus(statusFont);

    const int padX = qRound(20 * scale);
    const int padY = qRound(16 * scale);
    const int rowH = qRound(28 * scale);
    const int rowGap = qRound(4 * scale);
    const int headerH = qRound(32 * scale);
    const int footerH = qRound(24 * scale);
    const int dividerH = qRound(10 * scale);

    const int contentH = headerH + dividerH + (items.size() * rowH) + ((items.size() - 1) * rowGap) + dividerH + footerH;
    const int totalH = contentH + 2 * padY;

    int maxKeyW = 0;
    int maxNameW = 0;
    int maxDescW = 0;
    for (const auto &it : items) {
        maxKeyW = qMax(maxKeyW, fmKey.horizontalAdvance(it.key));
        maxNameW = qMax(maxNameW, fmName.horizontalAdvance(it.name));
        maxDescW = qMax(maxDescW, fmDesc.horizontalAdvance(it.desc));
    }
    const int keyPillW = maxKeyW + qRound(16 * scale);
    const int statusPillW = qRound(68 * scale);
    const int gap = qRound(12 * scale);
    const int minW = qRound(520 * scale);
    const int neededW = padX + keyPillW + gap + maxNameW + gap + maxDescW + gap + statusPillW + padX;
    const int totalW = qMax(minW, neededW);

    QImage img(totalW, totalH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal bw = qMax(1.0, 1.6 * scale);
    const qreal bm = bw / 2.0;
    const QRectF cardRect(bm, bm, totalW - 2 * bm, totalH - 2 * bm);
    const qreal radius = 14.0 * scale;

    // Card background & subtle neon border
    const QColor bgCol = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 28, 248));
    const QColor borderCol(90, 110, 140, 180);
    p.setPen(QPen(borderCol, bw));
    p.setBrush(bgCol);
    p.drawRoundedRect(cardRect, radius, radius);

    // 1. Header
    qreal curY = padY;
    const QString titleText = QStringLiteral("⌘  SHORTCUTS CHEAT SHEET (Holding %1)").arg(effLeader);
    p.setFont(titleFont);
    p.setPen(QColor(255, 255, 255));
    p.drawText(QRectF(padX, curY, totalW - 2 * padX, headerH), Qt::AlignLeft | Qt::AlignVCenter, titleText);
    curY += headerH;

    // Header divider line
    p.setPen(QPen(QColor(255, 255, 255, 35), 1.0 * scale));
    p.drawLine(QPointF(padX, curY + dividerH / 2.0), QPointF(totalW - padX, curY + dividerH / 2.0));
    curY += dividerH;

    // 2. Rows
    for (int i = 0; i < items.size(); ++i) {
        const auto &it = items.at(i);
        const QRectF rowRect(padX, curY, totalW - 2 * padX, rowH);

        if (it.isActive) {
            p.setPen(QPen(it.activeColor.lighter(120), 1.0 * scale));
            p.setBrush(QColor(it.activeColor.red(), it.activeColor.green(), it.activeColor.blue(), 35));
            p.drawRoundedRect(rowRect, 6.0 * scale, 6.0 * scale);
        }

        // Keycap Pill
        const qreal pillH = rowH - qRound(6 * scale);
        const QRectF kRect(padX + qRound(4 * scale), curY + (rowH - pillH) / 2.0, keyPillW, pillH);
        p.setPen(QPen(it.isActive ? it.activeColor : QColor(100, 115, 135, 160), 1.0 * scale));
        p.setBrush(it.isActive ? QColor(it.activeColor.red(), it.activeColor.green(), it.activeColor.blue(), 60) : QColor(32, 38, 50, 220));
        p.drawRoundedRect(kRect, 4.0 * scale, 4.0 * scale);

        p.setFont(keyFont);
        p.setPen(it.isActive ? QColor(255, 255, 255) : QColor(220, 230, 245));
        p.drawText(kRect, Qt::AlignCenter, it.key);

        // Name
        qreal xPos = kRect.right() + gap;
        p.setFont(nameFont);
        p.setPen(it.isActive ? it.activeColor : QColor(255, 255, 255));
        p.drawText(QRectF(xPos, curY, maxNameW + qRound(4 * scale), rowH), Qt::AlignLeft | Qt::AlignVCenter, it.name);
        xPos += maxNameW + gap;

        // Desc
        p.setFont(descFont);
        p.setPen(QColor(160, 175, 195));
        p.drawText(QRectF(xPos, curY, totalW - padX - statusPillW - gap - xPos, rowH), Qt::AlignLeft | Qt::AlignVCenter, it.desc);

        // Status badge on the far right
        const QRectF sRect(totalW - padX - statusPillW, curY + (rowH - pillH) / 2.0, statusPillW, pillH);
        p.setFont(statusFont);
        if (!it.customStatus.isEmpty()) {
            const bool highlight = (it.customStatus == QStringLiteral("ZOOMED") || it.customStatus == QStringLiteral("ON"));
            p.setPen(QPen(highlight ? it.activeColor : QColor(80, 95, 115, 100), 1.0 * scale));
            p.setBrush(highlight ? QColor(it.activeColor.red(), it.activeColor.green(), it.activeColor.blue(), 50) : QColor(25, 30, 40, 120));
            p.drawRoundedRect(sRect, pillH / 2.0, pillH / 2.0);
            p.setPen(highlight ? QColor(255, 255, 255) : QColor(140, 155, 175));
            p.drawText(sRect, Qt::AlignCenter, it.customStatus);
        } else if (it.isActive) {
            p.setPen(QPen(it.activeColor, 1.0 * scale));
            p.setBrush(QColor(it.activeColor.red(), it.activeColor.green(), it.activeColor.blue(), 50));
            p.drawRoundedRect(sRect, pillH / 2.0, pillH / 2.0);
            p.setPen(QColor(255, 255, 255));
            p.drawText(sRect, Qt::AlignCenter, QStringLiteral("ACTIVE"));
        } else {
            p.setPen(QPen(QColor(80, 95, 115, 100), 1.0 * scale));
            p.setBrush(QColor(25, 30, 40, 120));
            p.drawRoundedRect(sRect, pillH / 2.0, pillH / 2.0);
            p.setPen(QColor(120, 135, 155));
            p.drawText(sRect, Qt::AlignCenter, QStringLiteral("READY"));
        }

        curY += rowH + rowGap;
    }

    // Footer divider line
    p.setPen(QPen(QColor(255, 255, 255, 35), 1.0 * scale));
    p.drawLine(QPointF(padX, curY + dividerH / 2.0), QPointF(totalW - padX, curY + dividerH / 2.0));
    curY += dividerH;

    // 3. Footer
    const QString footerText = QStringLiteral("Tip: Release %1 to dismiss cheat sheet • Mode stays active until Esc or Enter").arg(effLeader);
    p.setFont(descFont);
    p.setPen(QColor(140, 155, 175));
    p.drawText(QRectF(padX, curY, totalW - 2 * padX, footerH), Qt::AlignCenter, footerText);

    p.end();
    return img;
}

inline QImage renderHudCrossWorkspaceActionDialog(
    qreal scale,
    const LeapKTheme::Theme &theme,
    const QString &windowTitle,
    const QString &windowClass,
    const QString &sourceWsName,
    const QString &currentWsName,
    QRectF &outJumpRect,
    QRectF &outMoveRect,
    QRectF &outPinRect,
    QRectF &outCancelRect)
{
    QFont titleFont(QStringLiteral("sans-serif"));
    titleFont.setPixelSize(qMax(11, qRound(13.5 * scale)));
    titleFont.setBold(true);

    QFont subFont(QStringLiteral("sans-serif"));
    subFont.setPixelSize(qMax(10, qRound(11.0 * scale)));

    QFont keyFont(QStringLiteral("monospace"));
    keyFont.setPixelSize(qMax(10, qRound(11.5 * scale)));
    keyFont.setBold(true);

    QFont actionFont(QStringLiteral("sans-serif"));
    actionFont.setPixelSize(qMax(11, qRound(12.0 * scale)));
    actionFont.setBold(true);

    QFont descFont(QStringLiteral("sans-serif"));
    descFont.setPixelSize(qMax(9, qRound(10.0 * scale)));

    QFont tagFont(QStringLiteral("sans-serif"));
    tagFont.setPixelSize(qMax(8, qRound(9.0 * scale)));
    tagFont.setBold(true);

    const int padX = qRound(22 * scale);
    const int padY = qRound(18 * scale);
    const int headerH = qRound(56 * scale);
    const int dividerH = qRound(12 * scale);
    const int rowH = qRound(44 * scale);
    const int rowGap = qRound(8 * scale);
    const int footerH = qRound(32 * scale);

    const int totalW = qRound(580 * scale);
    const int contentH = headerH + dividerH + (3 * rowH) + (2 * rowGap) + dividerH + footerH;
    const int totalH = contentH + 2 * padY;

    QImage img(totalW, totalH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal bw = qMax(1.0, 1.6 * scale);
    const qreal bm = bw / 2.0;
    const QRectF cardRect(bm, bm, totalW - 2 * bm, totalH - 2 * bm);
    const qreal radius = 14.0 * scale;

    const QColor bgCol = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 28, 248));
    const QColor borderCol = theme.resolveColor(QStringLiteral("$borderColor"), QColor(90, 115, 150, 180));
    p.setPen(QPen(borderCol, bw));
    p.setBrush(bgCol);
    p.drawRoundedRect(cardRect, radius, radius);

    // 1. Header
    qreal curY = padY;
    const QString titleText = QStringLiteral("🔀  CROSS-WORKSPACE WINDOW ACTION");
    p.setFont(titleFont);
    p.setPen(QColor(255, 255, 255));
    p.drawText(QRectF(padX, curY, totalW - 2 * padX, qRound(22 * scale)), Qt::AlignLeft | Qt::AlignVCenter, titleText);

    // Window info line
    QFontMetrics fmSub(subFont);
    const QString rawWinDesc = windowTitle.isEmpty()
        ? (!windowClass.isEmpty() ? windowClass : QStringLiteral("Selected Window"))
        : (!windowClass.isEmpty() ? (windowTitle + QStringLiteral(" (") + windowClass + QStringLiteral(")")) : windowTitle);
    const QString elidedWinDesc = fmSub.elidedText(rawWinDesc, Qt::ElideRight, totalW - 2 * padX);

    p.setFont(subFont);
    p.setPen(QColor(200, 215, 235));
    p.drawText(QRectF(padX, curY + qRound(22 * scale), totalW - 2 * padX, qRound(18 * scale)),
               Qt::AlignLeft | Qt::AlignVCenter, elidedWinDesc);

    // Workspace transfer info line
    const QString wsTransferText = QStringLiteral("Window workspace: %1   ➜   Current workspace: %2")
        .arg(sourceWsName.isEmpty() ? QStringLiteral("Other") : sourceWsName)
        .arg(currentWsName.isEmpty() ? QStringLiteral("Current") : currentWsName);
    p.setPen(QColor(135, 160, 190));
    p.drawText(QRectF(padX, curY + qRound(38 * scale), totalW - 2 * padX, qRound(18 * scale)),
               Qt::AlignLeft | Qt::AlignVCenter, wsTransferText);

    curY += headerH;

    // Header divider line
    p.setPen(QPen(QColor(255, 255, 255, 35), 1.0 * scale));
    p.drawLine(QPointF(padX, curY + dividerH / 2.0), QPointF(totalW - padX, curY + dividerH / 2.0));
    curY += dividerH;

    struct ActionRowDef {
        QString keyPill;
        QString title;
        QString desc;
        QString tagText;
        QColor accent;
        bool isDefault;
    };

    const QList<ActionRowDef> rows = {
        {
            QStringLiteral("Enter / J / 1"),
            QStringLiteral("Jump to Workspace"),
            QStringLiteral("Switch to %1 and focus this window").arg(sourceWsName),
            QStringLiteral("DEFAULT"),
            QColor(46, 204, 113),
            true
        },
        {
            QStringLiteral("M / 2"),
            QStringLiteral("Move to Current Workspace"),
            QStringLiteral("Pull window into %1 on current desktop").arg(currentWsName),
            QStringLiteral("MOVE"),
            QColor(52, 152, 219),
            false
        },
        {
            QStringLiteral("P / 3"),
            QStringLiteral("Pin / Both Workspaces"),
            sourceWsName.trimmed().isEmpty() || sourceWsName == currentWsName
                ? QStringLiteral("Make window visible across workspaces")
                : QStringLiteral("Pin window to both %1 and %2").arg(sourceWsName, currentWsName),
            QStringLiteral("PIN"),
            QColor(245, 166, 35),
            false
        }
    };

    const int keyPillW = qRound(115 * scale);
    const int tagPillW = qRound(68 * scale);
    const int gap = qRound(12 * scale);

    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows.at(i);
        const QRectF rowRect(padX, curY, totalW - 2 * padX, rowH);

        const QRectF unscaledRow(rowRect.x() / scale, rowRect.y() / scale, rowRect.width() / scale, rowRect.height() / scale);
        if (i == 0) outJumpRect = unscaledRow;
        else if (i == 1) outMoveRect = unscaledRow;
        else if (i == 2) outPinRect = unscaledRow;

        if (r.isDefault) {
            p.setPen(QPen(r.accent.lighter(130), 1.2 * scale));
            p.setBrush(QColor(r.accent.red(), r.accent.green(), r.accent.blue(), 40));
        } else {
            p.setPen(QPen(QColor(85, 105, 130, 130), 1.0 * scale));
            p.setBrush(QColor(25, 32, 45, 160));
        }
        p.drawRoundedRect(rowRect, 8.0 * scale, 8.0 * scale);

        const qreal pillH = rowH - qRound(12 * scale);
        const QRectF kRect(padX + qRound(6 * scale), curY + (rowH - pillH) / 2.0, keyPillW, pillH);
        p.setPen(QPen(r.isDefault ? r.accent : QColor(100, 115, 135, 180), 1.0 * scale));
        p.setBrush(r.isDefault ? QColor(r.accent.red(), r.accent.green(), r.accent.blue(), 70) : QColor(36, 44, 58, 220));
        p.drawRoundedRect(kRect, 5.0 * scale, 5.0 * scale);

        p.setFont(keyFont);
        p.setPen(QColor(255, 255, 255));
        p.drawText(kRect, Qt::AlignCenter, r.keyPill);

        const qreal textX = kRect.right() + gap;
        const qreal textW = rowRect.right() - tagPillW - gap - textX;

        p.setFont(actionFont);
        p.setPen(r.isDefault ? r.accent.lighter(120) : QColor(255, 255, 255));
        p.drawText(QRectF(textX, curY + qRound(5 * scale), textW, qRound(18 * scale)),
                   Qt::AlignLeft | Qt::AlignVCenter, r.title);

        p.setFont(descFont);
        p.setPen(QColor(165, 180, 200));
        p.drawText(QRectF(textX, curY + qRound(23 * scale), textW, qRound(16 * scale)),
                   Qt::AlignLeft | Qt::AlignVCenter, r.desc);

        const QRectF tagRect(rowRect.right() - tagPillW - qRound(8 * scale), curY + (rowH - pillH) / 2.0, tagPillW, pillH);
        p.setFont(tagFont);
        p.setPen(QPen(r.accent, 1.0 * scale));
        p.setBrush(QColor(r.accent.red(), r.accent.green(), r.accent.blue(), r.isDefault ? 55 : 30));
        p.drawRoundedRect(tagRect, pillH / 2.0, pillH / 2.0);
        p.setPen(r.isDefault ? QColor(255, 255, 255) : r.accent.lighter(110));
        p.drawText(tagRect, Qt::AlignCenter, r.tagText);

        curY += rowH + rowGap;
    }

    // Footer divider line
    p.setPen(QPen(QColor(255, 255, 255, 35), 1.0 * scale));
    p.drawLine(QPointF(padX, curY + dividerH / 2.0), QPointF(totalW - padX, curY + dividerH / 2.0));
    curY += dividerH;

    // Footer / Cancel row
    const QRectF cancelRow(padX, curY, totalW - 2 * padX, footerH);
    outCancelRect = QRectF(cancelRow.x() / scale, cancelRow.y() / scale, cancelRow.width() / scale, cancelRow.height() / scale);

    const qreal cancelPillW = qRound(65 * scale);
    const qreal cancelPillH = footerH - qRound(8 * scale);
    const QRectF escPill(padX + qRound(6 * scale), curY + (footerH - cancelPillH) / 2.0, cancelPillW, cancelPillH);
    p.setPen(QPen(QColor(110, 125, 145, 140), 1.0 * scale));
    p.setBrush(QColor(36, 44, 58, 200));
    p.drawRoundedRect(escPill, 4.0 * scale, 4.0 * scale);
    p.setFont(keyFont);
    p.setPen(QColor(200, 215, 230));
    p.drawText(escPill, Qt::AlignCenter, QStringLiteral("Esc"));

    p.setFont(descFont);
    p.setPen(QColor(145, 160, 180));
    const QRectF footerTextRect(escPill.right() + gap, curY, totalW - 2 * padX - escPill.width() - gap, footerH);
    p.drawText(footerTextRect, Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Return to Super Jump  •  Click any row or press key to select"));

    p.end();
    return img;
}

inline QImage renderHudPinWorkspaceDialog(
    qreal scale,
    const LeapKTheme::Theme &theme,
    const QString &windowTitle,
    const QString &windowClass,
    const QList<LeapKWorkspace::WorkspaceInfo> &workspaces,
    const QSet<int> &currentPinnedWs,
    bool isCurrentlyPinned,
    QList<QRectF> &outRowRects,
    QRectF &outCancelRect,
    bool isSendMode = false,
    int originWorkspace = 0)
{
    outRowRects.clear();
    outCancelRect = QRectF();

    QFont titleFont(QStringLiteral("sans-serif"));
    titleFont.setPixelSize(qMax(11, qRound(13.5 * scale)));
    titleFont.setBold(true);

    QFont subFont(QStringLiteral("sans-serif"));
    subFont.setPixelSize(qMax(10, qRound(11.0 * scale)));

    QFont keyFont(QStringLiteral("monospace"));
    keyFont.setPixelSize(qMax(10, qRound(11.5 * scale)));
    keyFont.setBold(true);

    QFont actionFont(QStringLiteral("sans-serif"));
    actionFont.setPixelSize(qMax(11, qRound(12.0 * scale)));
    actionFont.setBold(true);

    QFont descFont(QStringLiteral("sans-serif"));
    descFont.setPixelSize(qMax(9, qRound(10.0 * scale)));

    QFont tagFont(QStringLiteral("sans-serif"));
    tagFont.setPixelSize(qMax(8, qRound(9.0 * scale)));
    tagFont.setBold(true);

    const int padX = qRound(22 * scale);
    const int padY = qRound(18 * scale);
    const int headerH = qRound(56 * scale);
    const int dividerH = qRound(12 * scale);
    const int rowH = qRound(42 * scale);
    const int rowGap = qRound(6 * scale);
    const int footerH = qRound(32 * scale);

    struct PinRowDef {
        QString keyPill;
        QString title;
        QString desc;
        QString tagText;
        QColor accent;
        bool isSelected;
    };

    QList<PinRowDef> rows;
    const bool isPinnedToAll = currentPinnedWs.contains(0) || (isCurrentlyPinned && currentPinnedWs.isEmpty());

    if (isSendMode) {
        if (originWorkspace >= 1 && originWorkspace <= workspaces.size()) {
            const auto &originWs = workspaces.at(originWorkspace - 1);
            rows.append({
                QStringLiteral("M / 0"),
                QStringLiteral("Previous: %1").arg(originWs.name),
                QStringLiteral("Send window back to your previous workspace"),
                QStringLiteral("PULL-BACK"),
                QColor(46, 204, 113),
                false
            });
        }
        const char homeRowKeys[] = "ASDFGHJKLQWERTYUIOPZXCVBNM";
        const int homeRowLen = sizeof(homeRowKeys) - 1;
        for (int i = 0; i < workspaces.size(); ++i) {
            const auto &ws = workspaces.at(i);
            const int wsNum = i + 1;
            const QString wsName = ws.name.trimmed().isEmpty() ? QStringLiteral("Workspace %1").arg(wsNum) : ws.name.trimmed();
            const QColor wsCol = ws.color.isValid() ? ws.color : QColor(52, 152, 219);
            const QString keyPill = !ws.shortcutKey.isNull()
                ? QString(ws.shortcutKey.toUpper())
                : ((i < homeRowLen) ? QString(QLatin1Char(homeRowKeys[i])) : QString::number(wsNum));
            rows.append({
                keyPill,
                wsName,
                QStringLiteral("Send window to %1").arg(wsName),
                QStringLiteral("WS %1").arg(wsNum),
                wsCol,
                false
            });
        }
    } else {
        // Row 0: All Workspaces
        rows.append({
            QStringLiteral("A / 0"),
            QStringLiteral("All Workspaces"),
            QStringLiteral("Make window visible across every LeapK workspace"),
            isPinnedToAll ? QStringLiteral("✓ ALL") : QStringLiteral("ALL"),
            QColor(245, 166, 35),
            isPinnedToAll
        });

        // Rows 1..N: Individual Workspaces
        for (int i = 0; i < workspaces.size(); ++i) {
            const auto &ws = workspaces.at(i);
            const int wsNum = i + 1;
            const bool wsActive = currentPinnedWs.contains(wsNum);
            const QString wsName = ws.name.trimmed().isEmpty() ? QStringLiteral("Workspace %1").arg(wsNum) : ws.name.trimmed();
            const QColor wsCol = ws.color.isValid() ? ws.color : QColor(52, 152, 219);
            const QString keyPill = !ws.shortcutKey.isNull()
                ? QString(ws.shortcutKey.toUpper())
                : QString::number(wsNum);
            rows.append({
                keyPill,
                wsName,
                QStringLiteral("Pin window to %1").arg(wsName),
                wsActive ? QStringLiteral("✓ PINNED") : QStringLiteral("WS %1").arg(wsNum),
                wsCol,
                wsActive
            });
        }

        // Row for Unpin (if currently pinned)
        if (isCurrentlyPinned) {
            rows.append({
                QStringLiteral("U"),
                QStringLiteral("Unpin Window"),
                QStringLiteral("Remove window from pinned list; keep on current workspace only"),
                QStringLiteral("UNPIN"),
                QColor(231, 76, 60),
                false
            });
        }
    }

    const int totalW = qRound(580 * scale);
    const int contentH = headerH + dividerH + (rows.size() * rowH) + ((rows.size() - 1) * rowGap) + dividerH + footerH;
    const int totalH = contentH + 2 * padY;

    QImage img(totalW, totalH, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal bw = qMax(1.0, 1.6 * scale);
    const qreal bm = bw / 2.0;
    const QRectF cardRect(bm, bm, totalW - 2 * bm, totalH - 2 * bm);
    const qreal radius = 14.0 * scale;

    const QColor bgCol = theme.resolveColor(QStringLiteral("$bgSurface"), QColor(16, 20, 28, 248));
    const QColor borderCol = theme.resolveColor(QStringLiteral("$borderColor"), QColor(90, 115, 150, 180));
    p.setPen(QPen(borderCol, bw));
    p.setBrush(bgCol);
    p.drawRoundedRect(cardRect, radius, radius);

    // 1. Header
    qreal curY = padY;
    const QString titleText = isSendMode
        ? QStringLiteral("SEND WINDOW TO WORKSPACE")
        : QStringLiteral("PIN WINDOW TO WORKSPACES");
    p.setFont(titleFont);
    p.setPen(QColor(255, 255, 255));
    p.drawText(QRectF(padX, curY, totalW - 2 * padX, qRound(22 * scale)), Qt::AlignLeft | Qt::AlignVCenter, titleText);

    // Window info line
    QFontMetrics fmSub(subFont);
    const QString rawWinDesc = windowTitle.isEmpty()
        ? (!windowClass.isEmpty() ? windowClass : QStringLiteral("Selected Window"))
        : (!windowClass.isEmpty() ? (windowTitle + QStringLiteral(" (") + windowClass + QStringLiteral(")")) : windowTitle);
    const QString elidedWinDesc = fmSub.elidedText(rawWinDesc, Qt::ElideRight, totalW - 2 * padX);

    p.setFont(subFont);
    p.setPen(QColor(200, 215, 235));
    p.drawText(QRectF(padX, curY + qRound(22 * scale), totalW - 2 * padX, qRound(18 * scale)),
               Qt::AlignLeft | Qt::AlignVCenter, elidedWinDesc);

    // Status description line
    QString statusText;
    if (isSendMode) {
        statusText = QStringLiteral("Select destination workspace  •  Press A..L or 1..N to send window");
        p.setPen(QColor(52, 152, 219));
    } else if (!isCurrentlyPinned) {
        statusText = QStringLiteral("Status: Not pinned  •  Window stays strictly in its assigned workspace");
        p.setPen(QColor(135, 160, 190));
    } else if (isPinnedToAll) {
        statusText = QStringLiteral("Status: Pinned to ALL workspaces  •  Window stays visible across every workspace");
        p.setPen(QColor(245, 166, 35));
    } else {
        QStringList pinnedNames;
        for (int wsNum : currentPinnedWs) {
            if (wsNum >= 1 && wsNum <= workspaces.size()) {
                pinnedNames.append(workspaces.at(wsNum - 1).name);
            }
        }
        statusText = QStringLiteral("Status: Pinned to [%1]").arg(pinnedNames.join(QStringLiteral(", ")));
        p.setPen(QColor(52, 152, 219));
    }
    p.drawText(QRectF(padX, curY + qRound(38 * scale), totalW - 2 * padX, qRound(18 * scale)),
               Qt::AlignLeft | Qt::AlignVCenter, statusText);

    curY += headerH;

    // Header divider line
    p.setPen(QPen(QColor(255, 255, 255, 35), 1.0 * scale));
    p.drawLine(QPointF(padX, curY + dividerH / 2.0), QPointF(totalW - padX, curY + dividerH / 2.0));
    curY += dividerH;

    const int keyPillW = qRound(95 * scale);
    const int tagPillW = qRound(80 * scale);
    const int gap = qRound(12 * scale);

    for (int i = 0; i < rows.size(); ++i) {
        const auto &r = rows.at(i);
        const QRectF rowRect(padX, curY, totalW - 2 * padX, rowH);
        outRowRects.append(QRectF(rowRect.x() / scale, rowRect.y() / scale, rowRect.width() / scale, rowRect.height() / scale));

        if (r.isSelected) {
            p.setPen(QPen(r.accent.lighter(130), 1.2 * scale));
            p.setBrush(QColor(r.accent.red(), r.accent.green(), r.accent.blue(), 50));
        } else {
            p.setPen(QPen(QColor(85, 105, 130, 130), 1.0 * scale));
            p.setBrush(QColor(25, 32, 45, 160));
        }
        p.drawRoundedRect(rowRect, 8.0 * scale, 8.0 * scale);

        const qreal pillH = rowH - qRound(12 * scale);
        const QRectF kRect(padX + qRound(6 * scale), curY + (rowH - pillH) / 2.0, keyPillW, pillH);
        p.setPen(QPen(r.isSelected ? r.accent : QColor(100, 115, 135, 180), 1.0 * scale));
        p.setBrush(r.isSelected ? QColor(r.accent.red(), r.accent.green(), r.accent.blue(), 80) : QColor(36, 44, 58, 220));
        p.drawRoundedRect(kRect, 5.0 * scale, 5.0 * scale);

        p.setFont(keyFont);
        p.setPen(QColor(255, 255, 255));
        p.drawText(kRect, Qt::AlignCenter, r.keyPill);

        const qreal textX = kRect.right() + gap;
        const qreal textW = rowRect.right() - tagPillW - gap - textX;

        p.setFont(actionFont);
        p.setPen(r.isSelected ? r.accent.lighter(120) : QColor(255, 255, 255));
        p.drawText(QRectF(textX, curY + qRound(4 * scale), textW, qRound(18 * scale)),
                   Qt::AlignLeft | Qt::AlignVCenter, r.title);

        p.setFont(descFont);
        p.setPen(QColor(165, 180, 200));
        p.drawText(QRectF(textX, curY + qRound(20 * scale), textW, qRound(16 * scale)),
                   Qt::AlignLeft | Qt::AlignVCenter, r.desc);

        // Status / Tag pill on the right
        const QRectF tRect(rowRect.right() - tagPillW - qRound(6 * scale), curY + (rowH - pillH) / 2.0, tagPillW, pillH);
        p.setPen(QPen(r.isSelected ? r.accent : QColor(100, 115, 135, 160), 1.0 * scale));
        p.setBrush(r.isSelected ? QColor(r.accent.red(), r.accent.green(), r.accent.blue(), 60) : QColor(30, 38, 50, 180));
        p.drawRoundedRect(tRect, 4.0 * scale, 4.0 * scale);

        p.setFont(tagFont);
        p.setPen(r.isSelected ? r.accent.lighter(120) : QColor(200, 215, 230));
        p.drawText(tRect, Qt::AlignCenter, r.tagText);

        curY += rowH + rowGap;
    }

    // Footer divider line
    p.setPen(QPen(QColor(255, 255, 255, 35), 1.0 * scale));
    p.drawLine(QPointF(padX, curY + dividerH / 2.0), QPointF(totalW - padX, curY + dividerH / 2.0));
    curY += dividerH;

    // Footer / Cancel row
    const QRectF cancelRow(padX, curY, totalW - 2 * padX, footerH);
    outCancelRect = QRectF(cancelRow.x() / scale, cancelRow.y() / scale, cancelRow.width() / scale, cancelRow.height() / scale);

    const qreal cancelPillW = qRound(80 * scale);
    const qreal cancelPillH = footerH - qRound(8 * scale);
    const QRectF escPill(padX + qRound(6 * scale), curY + (footerH - cancelPillH) / 2.0, cancelPillW, cancelPillH);
    p.setPen(QPen(QColor(110, 125, 145, 140), 1.0 * scale));
    p.setBrush(QColor(36, 44, 58, 200));
    p.drawRoundedRect(escPill, 4.0 * scale, 4.0 * scale);
    p.setFont(keyFont);
    p.setPen(QColor(200, 215, 230));
    p.drawText(escPill, Qt::AlignCenter, QStringLiteral("Esc / ⌫"));

    p.setFont(descFont);
    p.setPen(QColor(145, 160, 180));
    const QRectF footerTextRect(escPill.right() + gap, curY, totalW - 2 * padX - escPill.width() - gap, footerH);
    const QString footerText = isSendMode
        ? QStringLiteral("Press A..L or 1..N / M to send window  •  Esc to cancel")
        : QStringLiteral("Return to Pin Mode  •  Click any row or press key to select");
    p.drawText(footerTextRect, Qt::AlignLeft | Qt::AlignVCenter, footerText);

    p.end();
    return img;
}

} // namespace OutlineBadge
