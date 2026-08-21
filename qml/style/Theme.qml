pragma Singleton
import QtQuick

QtObject {
    id: theme

    // ── Accent ───────────────────────────────────────────────────
    readonly property color accent:         "#0a84ff"
    readonly property color accentHover:    "#3399ff"
    readonly property color accentPressed:  "#006fe6"
    readonly property color accentSoft:     Qt.rgba(10/255, 132/255, 1, 0.18)
    readonly property color success:        "#34c759"
    readonly property color warning:        "#ff9f0a"
    readonly property color danger:         "#ff3b30"
    readonly property color purple:         "#af52de"
    readonly property color pink:           "#ff2d55"
    readonly property color teal:           "#5ac8fa"

    // ── Surfaces (aurora glass) ──────────────────────────────────
    readonly property color surface:        "#eef1f7"   // cool light base
    readonly property color surfaceCard:    Qt.rgba(1, 1, 1, 0.60)   // glass card
    readonly property color surfaceCardAlt: Qt.rgba(1, 1, 1, 0.40)
    readonly property color surfaceAlt:     Qt.rgba(1, 1, 1, 0.45)   // disabled btn base
    readonly property color surfaceRaised:  Qt.rgba(1, 1, 1, 0.92)
    readonly property color surfaceSunken:  Qt.rgba(0, 0, 0, 0.06)
    readonly property color border:         Qt.rgba(0, 0, 0, 0.09)
    readonly property color borderStrong:   Qt.rgba(0, 0, 0, 0.15)
    readonly property color hover:          Qt.rgba(0, 0, 0, 0.06)
    readonly property color pressed:        Qt.rgba(0, 0, 0, 0.12)
    readonly property color divider:        Qt.rgba(0, 0, 0, 0.07)

    // ── Sidebar (frosted, aurora shows through) ──────────────────
    readonly property color sidebarBg:         Qt.rgba(1, 1, 1, 0.74)
    readonly property color sidebarBgDark:     Qt.rgba(1, 1, 1, 0.56)
    readonly property color sidebarHover:      Qt.rgba(0, 0, 0, 0.06)
    readonly property color sidebarSelected:   Qt.rgba(0, 0, 0, 0.10)
    readonly property color sidebarText:       "#1d1d1f"
    readonly property color sidebarTextActive: "#000000"
    readonly property color sidebarDivider:    Qt.rgba(0, 0, 0, 0.08)
    readonly property color sidebarBrand:      "#1d1d1f"
    readonly property color sidebarMuted:      "#6e6e78"

    // ── Text (on light aurora) ───────────────────────────────────
    readonly property color textPrimary:    "#1d1d1f"
    readonly property color textSecondary:  "#3a3a40"
    readonly property color textTertiary:   "#6e6e78"
    readonly property color textOnAccent:   "#ffffff"
    readonly property color textOnDark:     "#ffffff"
    readonly property color textOnDarkMute: Qt.rgba(255, 255, 255, 0.55)

    // ── Geometry ──────────────────────────────────────────────────
    readonly property int   radiusXs:       6
    readonly property int   radiusSm:       8
    readonly property int   radius:         12
    readonly property int   radiusLg:       16
    readonly property int   radiusXl:       20
    readonly property int   radius2xl:      24
    readonly property int   radiusPill:     999

    readonly property int   spacingXs:      4
    readonly property int   spacingSm:      8
    readonly property int   spacing:        12
    readonly property int   spacingMd:      16
    readonly property int   spacingLg:      20
    readonly property int   spacingXl:      28
    readonly property int   spacing2xl:     36

    readonly property int   sidebarWidth:       240
    readonly property int   sidebarWidthCollapsed: 64
    readonly property int   titlebarHeight:     44
    readonly property int   statusbarHeight:    32

    readonly property int   fontXs:     10
    readonly property int   fontSm:     11
    readonly property int   fontMd:     13
    readonly property int   fontLg:     15
    readonly property int   fontXl:     18
    readonly property int   fontXxl:    22
    readonly property int   fontDisplay:34

    // ── Animation ─────────────────────────────────────────────────
    readonly property int   durInstant:  80
    readonly property int   durFast:     140
    readonly property int   dur:         240
    readonly property int   durSlow:     380
    readonly property int   durSpring:   520

    readonly property var easingStandard:  ({ type: Easing.Bezier, control1: Qt.point(0.4, 0.0), control2: Qt.point(0.2, 1.0) })
    readonly property var easingDecel:     ({ type: Easing.Bezier, control1: Qt.point(0.0, 0.0), control2: Qt.point(0.2, 1.0) })
    readonly property var easingAccel:     ({ type: Easing.Bezier, control1: Qt.point(0.4, 0.0), control2: Qt.point(1.0, 1.0) })
    readonly property var easingSpring:    Easing.OutBack
    readonly property var easingOvershoot: Easing.OutBack

    // ── Shadow ────────────────────────────────────────────────────
    readonly property int   shadowSm: 8
    readonly property int   shadowMd: 16
    readonly property int   shadowLg: 32

    // ── Legacy aliases ────────────────────────────────────────────
    readonly property color glassDivider:   divider
    readonly property color glassBase:      surfaceCard
    readonly property color glassBaseDark:  sidebarBg
    readonly property color glassHover:     surfaceCardAlt
    readonly property color glassPressed:   surfaceSunken
    readonly property color glassStroke:    border
}
