package com.volvision.galvan.recomp

/**
 * Classifies the current rendered UE5 frame (sampled at 320x144) so the launcher can:
 *  - Auto-dismiss both NOTICE screens ("HAEZDEV" and "v0.18.x") and EARLY ACCESS WARNING
 *  - Auto-click PLAY on the main menu and the user's chosen mode card (Adventure/Sandbox/Training)
 *  - Detect when a menu screen is open so controller D-pad auto-focuses (TAB) and B exits submenus
 *    without ever triggering ESC/Pause during gameplay.
 */
object WarningSkip {
    enum class Screen { BLACK, NOTICE, MAIN_MENU, MODE_SELECT, MENU_DARK, GAMEPLAY }

    fun classify(px: IntArray, w: Int, h: Int): Screen {
        val total = w * h
        var dark = 0
        var lit = 0
        for (i in 0 until total) {
            val c = px[i]
            val r = (c shr 16) and 255; val g = (c shr 8) and 255; val b = c and 255
            if (r < 40 && g < 40 && b < 40) dark++
            if (r + g + b > 90) lit++
        }
        if (lit <= total / 200) return Screen.BLACK
        val darkRatio = dark.toFloat() / total

        // 1) Mode-select screen: 3 light-gray card title bars across y = 0.67..0.77
        var cardsLit = 0
        val cardRanges = arrayOf(0.15f to 0.33f, 0.41f to 0.59f, 0.67f to 0.85f)
        val cy0 = (h * 0.67f).toInt(); val cy1 = (h * 0.77f).toInt()
        for ((fx0, fx1) in cardRanges) {
            val x0 = (w * fx0).toInt(); val x1 = (w * fx1).toInt()
            var cardBright = 0; var cardTot = 0
            for (y in cy0 until cy1) {
                val row = y * w
                for (x in x0 until x1) {
                    val c = px[row + x]
                    cardTot++
                    if (((c shr 16) and 255) > 120 && ((c shr 8) and 255) > 120 && (c and 255) > 120) cardBright++
                }
            }
            if (cardTot > 0 && cardBright.toFloat() / cardTot > 0.35f) cardsLit++
        }
        if (cardsLit >= 2) return Screen.MODE_SELECT

        // 2) Main menu: dark background + bright green Omnitrix on right half
        var omniGreen = 0
        for (y in (h * 0.52f).toInt() until (h * 0.88f).toInt()) {
            val row = y * w
            for (x in (w * 0.65f).toInt() until (w * 0.85f).toInt()) {
                val c = px[row + x]
                val r = (c shr 16) and 255; val g = (c shr 8) and 255; val b = c and 255
                if (g > 140 && g > (r * 1.4f).toInt() && g > (b * 1.4f).toInt()) omniGreen++
            }
        }
        if (darkRatio >= 0.50f && omniGreen >= 60) return Screen.MAIN_MENU

        // 3) NOTICE / EARLY ACCESS WARNING: dark screen + red title near top + white CONTINUE glow near bottom
        if (darkRatio >= 0.68f) {
            var red = 0
            for (y in (h * 0.12f).toInt() until (h * 0.34f).toInt()) {
                val row = y * w
                for (x in (w * 0.22f).toInt() until (w * 0.78f).toInt()) {
                    val c = px[row + x]
                    val r = (c shr 16) and 255; val g = (c shr 8) and 255; val b = c and 255
                    if (r > 95 && r > g * 2 && r > b * 2) red++
                }
            }
            var contWhite = 0
            for (y in (h * 0.77f).toInt() until (h * 0.89f).toInt()) {
                val row = y * w
                for (x in (w * 0.42f).toInt() until (w * 0.58f).toInt()) {
                    val c = px[row + x]
                    if (((c shr 16) and 255) > 135 && ((c shr 8) and 255) > 135 && (c and 255) > 135) contWhite++
                }
            }
            if (red >= 12 && contWhite >= 20) return Screen.NOTICE
            // Dark submenu (e.g. Changelog, Options, Omnitrix menu)
            return Screen.MENU_DARK
        }

        return Screen.GAMEPLAY
    }

    /** Finds the exact normalized (x, y) center of the lime-green PLAY text on MAIN_MENU (universal across all aspect ratios). */
    fun findPlayCenter(px: IntArray, w: Int, h: Int): Pair<Float, Float>? {
        val x0 = (w * 0.02f).toInt(); val x1 = (w * 0.24f).toInt()
        val y0 = (h * 0.30f).toInt(); val y1 = (h * 0.54f).toInt()
        var minX = w; var maxX = -1; var minY = h; var maxY = -1; var hits = 0
        for (y in y0 until y1) {
            val row = y * w
            for (x in x0 until x1) {
                val c = px[row + x]
                val r = (c shr 16) and 255; val g = (c shr 8) and 255; val b = c and 255
                if (g > 95 && g > (r * 1.12f).toInt() && g > (b * 1.45f).toInt()) {
                    hits++
                    if (x < minX) minX = x; if (x > maxX) maxX = x
                    if (y < minY) minY = y; if (y > maxY) maxY = y
                }
            }
        }
        if (hits < 8 || maxX < minX || maxY < minY) return null
        return ((minX + maxX) * 0.5f / w) to ((minY + maxY) * 0.5f / h)
    }

    fun isMenu(s: Screen): Boolean =
        s == Screen.NOTICE || s == Screen.MAIN_MENU || s == Screen.MODE_SELECT || s == Screen.MENU_DARK
}
