package com.volvision.galvan.recomp

import android.content.Context
import android.graphics.Color
import android.view.Gravity
import android.widget.FrameLayout
import android.widget.LinearLayout

/** Drag a button to move it; tap it to resize, hide or give it another key. */
class LayoutEditor(c: Context, private val onDone: () -> Unit) : FrameLayout(c) {
    private val controls = ControlsView(c, null)
    private val bar = LinearLayout(c).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER_HORIZONTAL }

    init {
        setBackgroundColor(Color.parseColor("#FF07130B"))
        isClickable = true
        addView(controls, LayoutParams(-1, -1))
        addView(bar, LayoutParams(Ui.dpi(c, 360f), -2, Gravity.CENTER))
        controls.onSelect = { build(it) }
        build(null)
    }

    private fun line(vararg views: Pair<android.view.View, Float>) = LinearLayout(context).apply {
        views.forEach { (v, weight) ->
            addView(v, LinearLayout.LayoutParams(0, Ui.dpi(context, 42f), weight).apply { marginStart = Ui.dpi(context, 3f); marginEnd = Ui.dpi(context, 3f) })
        }
    }

    private fun add(v: android.view.View, h: Int = -2) =
        bar.addView(v, LinearLayout.LayoutParams(-1, h).apply { topMargin = Ui.dpi(context, 6f) })

    private fun build(item: ControlsView.Item?) {
        val c = context
        bar.removeAllViews()
        add(Ui.text(c, item?.def?.label ?: "Drag a button to move it. Tap one to change it.", if (item == null) 16f else 22f, Ui.TEXT, Ui.bold(c)).apply { gravity = Gravity.CENTER })
        if (item != null) {
            fun save() { GalvanConfig.saveLayout(c, item.def.id, item.l); controls.reload() }
            add(settingRow(c, "swap", "Size", Slider(c, 60, 180, (item.l.size / item.def.size * 100).toInt(), "%") {
                item.l.size = item.def.size * it / 100f; save()
            }, 230f), Ui.dpi(c, 46f))
            if (item.def.id != "MENU") add(settingRow(c, "eye", "Show", Choice(c, listOf("OFF", "ON"), if (item.l.visible) 1 else 0) {
                item.l.visible = it == 1; save()
            }, 150f), Ui.dpi(c, 46f))
            if (item.def.kind == GalvanConfig.Kind.BUTTON && item.def.id != "MENU") {
                val choices = GalvanConfig.keyChoices
                fun index() = choices.indexOfFirst { it.second == item.l.key }.coerceAtLeast(0)
                lateinit var label: Tile
                fun step(n: Int) { item.l.key = choices[(index() + n + choices.size) % choices.size].second; save(); label.title = "Presses: ${choices[index()].first}" }
                label = Tile(c, "keyboard", "Presses: ${choices[index()].first}", sound = "toggle") { step(1) }
                add(line(Tile(c, "back", "Previous", sound = "toggle") { step(-1) } to 1f, label to 1.5f))
            }
        }
        add(Tile(c, "eye", if (controls.showHidden) "Hide the unused buttons" else "Show more buttons", sound = "toggle") {
            controls.showHidden = !controls.showHidden; build(item)
        }, Ui.dpi(c, 42f))
        add(line(
            Tile(c, "reset", "Reset", sound = "back") { GalvanConfig.resetLayout(c); controls.selected = null; controls.reload(); build(null) } to 1f,
            Tile(c, "detail", if (GalvanConfig.bool(c, "edit_grid", false)) "Grid on" else "Grid off", sound = "toggle") {
                GalvanConfig.put(c, "edit_grid", !GalvanConfig.bool(c, "edit_grid", false)); controls.reload(); build(item)
            } to 1f,
            Tile(c, "check", "Done", primary = true, sound = "select") { onDone() } to 1f))
    }
}
