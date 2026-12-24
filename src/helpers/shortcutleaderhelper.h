/*
    SPDX-FileCopyrightText: 2026 Grzegorz Malinowski
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <QKeySequence>
#include <QList>
#include <QString>
#include <QStringList>
#include <Qt>

namespace LeapKShortcutLeader {

enum class HudLeaderMode : int {
    Auto = 0,
    Meta = 1,
    Alt = 2,
    Ctrl = 3
};

enum class ActiveLeader : int {
    Meta = 1,
    Alt = 2,
    Ctrl = 3
};

inline HudLeaderMode clampHudLeaderMode(int raw)
{
    return (raw >= 0 && raw <= 3) ? static_cast<HudLeaderMode>(raw) : HudLeaderMode::Auto;
}

inline ActiveLeader resolveLeaderFromSequences(const QList<QKeySequence> &sequences)
{
    for (const QKeySequence &seq : sequences) {
        if (seq.isEmpty()) {
            continue;
        }
        const Qt::KeyboardModifiers mods = seq[0].keyboardModifiers();
        if (mods & Qt::MetaModifier) {
            return ActiveLeader::Meta;
        }
        if (mods & Qt::AltModifier) {
            return ActiveLeader::Alt;
        }
        if (mods & Qt::ControlModifier) {
            return ActiveLeader::Ctrl;
        }
    }
    return ActiveLeader::Meta;
}

inline ActiveLeader resolveActiveLeader(HudLeaderMode mode, const QList<QKeySequence> &jumpSequences)
{
    switch (mode) {
    case HudLeaderMode::Meta:
        return ActiveLeader::Meta;
    case HudLeaderMode::Alt:
        return ActiveLeader::Alt;
    case HudLeaderMode::Ctrl:
        return ActiveLeader::Ctrl;
    case HudLeaderMode::Auto:
    default:
        return resolveLeaderFromSequences(jumpSequences);
    }
}

inline QString leaderDisplayName(ActiveLeader leader)
{
    switch (leader) {
    case ActiveLeader::Alt:
        return QStringLiteral("Alt");
    case ActiveLeader::Ctrl:
        return QStringLiteral("Ctrl");
    case ActiveLeader::Meta:
    default:
        return QStringLiteral("Meta");
    }
}

inline ActiveLeader resolveSecondaryActionMod(ActiveLeader leader)
{
    // Keep Alt as secondary in-HUD modifier unless Alt itself is the HUD leader,
    // in which case Meta takes over Pull/Drop/Pin/Search secondary actions cleanly.
    return (leader == ActiveLeader::Alt) ? ActiveLeader::Meta : ActiveLeader::Alt;
}

inline QString secondaryActionModDisplayName(ActiveLeader leader)
{
    return leaderDisplayName(resolveSecondaryActionMod(leader));
}

inline bool isLeaderKey(int key, ActiveLeader leader)
{
    switch (leader) {
    case ActiveLeader::Meta:
        return key == Qt::Key_Meta || key == Qt::Key_Super_L || key == Qt::Key_Super_R;
    case ActiveLeader::Alt:
        // Never treat Qt::Key_AltGr as Alt leader so international accented typing stays intact.
        return key == Qt::Key_Alt;
    case ActiveLeader::Ctrl:
        return key == Qt::Key_Control;
    }
    return false;
}

inline bool isLeaderModifierHeld(Qt::KeyboardModifiers mods, ActiveLeader leader)
{
    switch (leader) {
    case ActiveLeader::Meta:
        return (mods & Qt::MetaModifier) != 0;
    case ActiveLeader::Alt:
        return (mods & Qt::AltModifier) != 0 && !(mods & Qt::GroupSwitchModifier);
    case ActiveLeader::Ctrl:
        return (mods & Qt::ControlModifier) != 0;
    }
    return false;
}

inline bool isLeaderOnly(Qt::KeyboardModifiers mods, ActiveLeader leader)
{
    const bool hasMeta = (mods & Qt::MetaModifier) != 0;
    const bool hasAlt = (mods & Qt::AltModifier) != 0 && !(mods & Qt::GroupSwitchModifier);
    const bool hasCtrl = (mods & Qt::ControlModifier) != 0;
    const bool hasShift = (mods & Qt::ShiftModifier) != 0;
    if (hasShift) {
        return false;
    }
    switch (leader) {
    case ActiveLeader::Meta:
        return hasMeta && !hasAlt && !hasCtrl;
    case ActiveLeader::Alt:
        return hasAlt && !hasMeta && !hasCtrl;
    case ActiveLeader::Ctrl:
        return hasCtrl && !hasMeta && !hasAlt;
    }
    return false;
}

inline bool isSecondaryActionModActive(Qt::KeyboardModifiers mods, ActiveLeader leader)
{
    const ActiveLeader secondary = resolveSecondaryActionMod(leader);
    if (secondary == ActiveLeader::Meta) {
        return (mods & Qt::MetaModifier) != 0
            && !(mods & Qt::ControlModifier)
            && !(mods & Qt::AltModifier);
    }
    return (mods & Qt::AltModifier) != 0
        && !(mods & Qt::GroupSwitchModifier)
        && !(mods & Qt::ControlModifier);
}

inline ActiveLeader resolveLeaderFromShortcutConfigValue(const QString &rawEntry)
{
    if (rawEntry.trimmed().isEmpty()) {
        return ActiveLeader::Meta;
    }
    const QStringList parts = rawEntry.split(QLatin1Char(','));
    if (parts.isEmpty()) {
        return ActiveLeader::Meta;
    }
    const QString activePart = parts.first().trimmed();
    if (activePart.isEmpty() || activePart == QLatin1String("none")) {
        return ActiveLeader::Meta;
    }
    const QStringList seqTexts = activePart.split(QLatin1Char('\t'), Qt::SkipEmptyParts);
    QList<QKeySequence> seqs;
    for (const QString &txt : seqTexts) {
        const QKeySequence seq = QKeySequence::fromString(txt.trimmed(), QKeySequence::PortableText);
        if (!seq.isEmpty()) {
            seqs.append(seq);
        }
    }
    if (seqs.isEmpty()) {
        const QKeySequence seq = QKeySequence::fromString(activePart, QKeySequence::NativeText);
        if (!seq.isEmpty()) {
            seqs.append(seq);
        }
    }
    return resolveLeaderFromSequences(seqs);
}

} // namespace LeapKShortcutLeader
