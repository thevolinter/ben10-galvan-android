package com.volvision.galvan.recomp

import android.content.Context
import android.content.SharedPreferences
import java.io.File

/** Kept apart from the game screen so the launcher never loads the native library early. */
object EngineState { @Volatile var booted = false }

/** Settings shared by the launcher and the game screen. */
object GalvanConfig {
    const val GAME_DIR = "/storage/emulated/0/galvan"
    const val DEFAULT_EXE = "$GAME_DIR/Galvan/Binaries/Win64/Galvan-Win64-Shipping.exe"

    const val MODE_KBM = 0
    const val MODE_PAD = 1
    const val MODE_HYBRID = 2
    const val MODE_AUTO = 3

    fun prefs(ctx: Context): SharedPreferences = ctx.getSharedPreferences("galvan_launcher_v65", Context.MODE_PRIVATE)
    fun int(c: Context, k: String, d: Int) = prefs(c).getInt(k, d)
    fun bool(c: Context, k: String, d: Boolean) = prefs(c).getBoolean(k, d)
    fun float(c: Context, k: String, d: Float) = prefs(c).getFloat(k, d)
    fun put(c: Context, k: String, v: Int) = prefs(c).edit().putInt(k, v).apply()
    fun put(c: Context, k: String, v: Boolean) = prefs(c).edit().putBoolean(k, v).apply()
    fun put(c: Context, k: String, v: Float) = prefs(c).edit().putFloat(k, v).apply()

    fun exePath(c: Context): String = prefs(c).getString("exe_path", DEFAULT_EXE) ?: DEFAULT_EXE

    // ---------------- graphics ----------------
    val renderScales = intArrayOf(45, 55, 65, 75, 85)

    /** Order: scale index, textures, shadows, effects, view distance, post, foliage, FXAA, AO, bloom, aniso, fps cap */
    private val gfxKeys = listOf("g_scale", "g_tex", "g_shadow", "g_fx", "g_view", "g_post", "g_foliage", "g_aa", "g_ao", "g_bloom", "g_aniso", "g_fps")
    val gfxPresets = linkedMapOf(
        "Battery"  to intArrayOf(0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 4, 30),
        "Smooth"   to intArrayOf(1, 2, 1, 1, 1, 1, 0, 1, 0, 1, 4, 0),
        "Balanced" to intArrayOf(2, 3, 1, 2, 2, 1, 1, 1, 0, 1, 8, 0),
        "Beauty"   to intArrayOf(4, 3, 2, 3, 3, 2, 2, 1, 1, 1, 16, 60))
    private val gfxDefaults = gfxPresets.getValue("Smooth")

    // v7.3.4: Zero Shadows + Zero MSAA + Fast FXAA + Bright Rain/Snow + Crisp UI + Max FPS
    private val lockedGfx = mapOf(
        "g_scale" to 1,    // 55% (~1104x624 swapchain, -30% post/VFX fillrate + lower heat)
        "g_tex" to 2,      // High textures (sharp without heavy VRAM/CPU)
        "g_shadow" to 0,   // Shadows 100% OFF
        "g_fx" to 0,       // Lowest Niagara/particle overhead
        "g_view" to 0,     // Low view distance (slashes Sandbox tree/building CPU drawcalls)
        "g_post" to 1,     // Keeps EyeAdaptation bright (removes dark filter)
        "g_foliage" to 0,  // Sparse foliage (fewer CPU drawcalls)
        "g_aa" to 1,       // Fast FXAA only (MSAA 100% OFF)
        "g_ao" to 0,       // AO OFF
        "g_bloom" to 0,    // Bloom OFF
        "g_aniso" to 4     // 4x anisotropic filtering
    )

    private fun ensureV71Defaults(c: Context) {
        if (!bool(c, "gfx_v722_migrated", false)) {
            lockedGfx.forEach { (k, v) -> put(c, k, v) }
            put(c, "g_mblur", false)
            put(c, "g_dof", false)
            put(c, "g_vsync", false)
            put(c, "g_lod", 0)
            put(c, "auto_skip_intro", true)
            put(c, "game_audio", true)
            if (int(c, "start_mode", 3) !in 2..4) put(c, "start_mode", 3)
            if (!bool(c, "gfx_v71_migrated", false)) {
                put(c, "layout_preset", 4)
                put(c, "input_mode", MODE_HYBRID)
                put(c, "sens_x", 120)
                put(c, "sens_y", 85)
                put(c, "gfx_v71_migrated", true)
            }
            put(c, "gfx_v72_migrated", true)
            put(c, "gfx_v722_migrated", true)
        }
        if (!bool(c, "gfx_v112_migrated", false)) {
            put(c, "g_fps", 60)
            put(c, "game_audio", true)
            put(c, "auto_skip_intro", true)
            put(c, "gfx_v112_migrated", true)
        }
        if (!bool(c, "gfx_v121_migrated", false)) {
            put(c, "g_fps", 60)
            put(c, "gfx_v121_migrated", true)
        }
        if (!bool(c, "gfx_v122_migrated", false)) {
            put(c, "g_fps", 60)
            put(c, "g_fg_2x", true)
            put(c, "gfx_v122_migrated", true)
        }
    }

    fun gfx(c: Context, key: String): Int {
        ensureV71Defaults(c)
        if (key == "g_fps") return int(c, "g_fps", 60)
        return lockedGfx[key] ?: int(c, key, gfxDefaults[gfxKeys.indexOf(key)])
    }
    fun applyGfxPreset(c: Context, name: String) {
        val v = gfxPresets[name] ?: return
        gfxKeys.forEachIndexed { i, k -> put(c, k, v[i]) }
    }
    fun currentGfxPreset(c: Context): Int = gfxPresets.values.indexOfFirst { v -> gfxKeys.indices.all { gfx(c, gfxKeys[it]) == v[it] } }

    /** Aligns render dimensions to 16 pixels so Adreno tile/UBWC blits never leave a bottom-edge strip. */
    fun renderSize(c: Context, screenW: Int, screenH: Int): Pair<Int, Int> {
        val pct = renderScales[gfx(c, "g_scale").coerceIn(0, renderScales.size - 1)]
        val w = ((screenW * pct / 100).coerceIn(640, 1984)) and 15.inv()
        val h = ((w * screenH / screenW).coerceAtLeast(368)) and 15.inv()
        return w to h
    }

    /** Extra command line for the engine. */
    fun cmdline(c: Context, w: Int, h: Int): String {
        ensureV71Defaults(c)
        val sb = StringBuilder("-ResX=$w -ResY=$h -NoVerifyGC")
        if (bool(c, "fast_boot", true)) sb.append(" -nosplash -nohmd")
        if (!bool(c, "game_audio", true)) sb.append(" -nosound")
        return sb.toString()
    }

    /** Writes the config files the runtime copies into the game's Saved folder before start. */
    fun writeEngineConfig(c: Context, w: Int, h: Int) {
        val tex = gfx(c, "g_tex"); val sh = gfx(c, "g_shadow"); val fx = gfx(c, "g_fx"); val view = gfx(c, "g_view")
        val post = gfx(c, "g_post"); val fol = gfx(c, "g_foliage"); val userCap = gfx(c, "g_fps")
        val internalCap = userCap // v12.1.0: Unlocked FPS cap (30 / 45 / 60 / 0=Max)
        val engine = buildString {
            appendLine("[SystemSettings]")
            listOf(
                "r.DynamicGlobalIlluminationMethod=0", "r.ReflectionMethod=0", "r.Shadow.Virtual.Enable=0",
                "r.Lumen.DiffuseIndirect.Allow=0", "r.Lumen.Reflections.Allow=0", "r.Lumen.HardwareRayTracing=0",
                "r.VolumetricCloud=0", "r.OneFrameThreadLag=1", "r.Vulkan.EnableDefrag=0", "r.ScreenPercentage=85", "r.Upscale.Quality=3", "r.TemporalAA.Upsampling=1", "r.EarlyZPass=2", "r.EarlyZPassOnlyMaterialMasking=1", "r.SkyAtmosphere.FastSkyLUT=1", "r.SkyAtmosphere.SampleCountMax=2",
                // v12.0.0: 32-bit R11G11B10F framebuffer + Low world materials (cuts GPU bandwidth & heat in half!)
                "r.MaterialQualityLevel=0",
                "r.SceneColorFormat=3",
                "r.TranslucentLightingVolume=0",
                "r.Distortion=0",
                "r.MaxLightsPerPixel=2",
                "p.ClothPhysics=0",
                // Persistent Vulkan shader/PSO cache: builds once, loads compiled shaders on every next launch
                "r.ShaderPipelineCache.Enabled=1",
                "r.ShaderPipelineCache.StartupMode=1",
                "r.ShaderPipelineCache.BatchSize=64",
                "r.ShaderPipelineCache.AutoSaveTime=30",
                "r.ShaderPipelineCache.PrecompileBatchTime=5",
                "r.PSOPrecaching=0",
                "r.Vulkan.WaitForIdleOnSubmit=0",
                "r.GTSyncType=1",
                "r.FinishCurrentFrame=0",
                "r.Vulkan.PipelineCacheLoad=1",
                "r.Vulkan.PipelineCacheFromShaderPipelineCache=1",
                // Eliminate CPU/GPU stalls & redundant passes for 30-40+ FPS in Sandbox
                "r.HZBOcclusion=0",
                "r.SeparateTranslucency=0",
                "r.SSR.Quality=0",
                "r.SSGI.Enable=0",
                "r.SubsurfaceScattering=0",
                "r.LensFlareQuality=0",
                "r.SceneColorFringeQuality=0",
                // v12.1.0: Restore bright, vibrant lighting + kill XLR8 radial speed-blur PostProcess materials
                "r.EyeAdaptationQuality=1",
                "r.AutoExposure.MinBrightness=0.65",
                "r.AutoExposure.MaxBrightness=1.0",
                "r.Color.Mid=0.52",
                "r.Tonemapper.Quality=1",
                "r.Tonemapper.GrainQuantization=0",
                "r.PostProcessAAQuality=2",
                "r.MotionBlur.Max=0",
                "r.MotionBlur.Amount=0",
                "r.LightFunctionQuality=0",
                "r.ParticleLightQuality=0",
                "r.TranslucencyLightingVolumeDim=4",
                "r.SkeletalMeshLODBias=0",
                "r.StaticMeshLODDistanceScale=3.0",
                "r.MinScreenRadiusForLights=0.08",
                "r.MinScreenRadiusForDepthPrepass=0.06",
                "r.Grass.Enable=0",
                "fx.MaxCPUParticlesPerEmitter=8",
                "fx.MaxNiagaraGPUParticlesSpawnPerFrame=32",
                "fx.Niagara.Scalability.MaxTotalParticles=256",
                "r.ParticleLODBias=2",
                "r.MeshDrawCommands.DynamicInstancing=1",
                "r.AllowPointLightCubemapShadows=0",
                "r.DistanceFieldAO=0",
                "r.AOQuality=0",
                "r.RefractionQuality=0",
                "r.TranslucencyVolumeBlur=0",
                "r.FastBlurThreshold=0",
                "r.LightShaftQuality=0",
                "r.DepthOfField.MaxSize=0",
                "r.ParallelShadows=0",
                "r.ParallelTranslucency=1",
                "r.AllowMultiThreadedShaderCreation=1",
                "r.UseShaderCaching=1",
                "TaskGraph.EnablePowerSavingThreadPriorityReduction=0",
                "r.SceneRenderTargetResizeMethod=2",
                "gc.TimeBetweenPurgingPendingKillObjects=120",
                "s.AsyncLoadingTimeLimit=25.0",
                "s.PriorityAsyncLoadingExtraTime=15.0",
                "s.LevelStreamingActorsUpdateTimeLimit=20.0",
                "r.Streaming.LimitPoolSizeToVRAM=1",
                "r.LightMaxDrawDistanceScale=0.5",
                "r.AllowStaticLighting=0",
                "a.URO.Enable=1", "a.URO.ForceAnimRate=2",
                "fx.Niagara.QualityLevel=0",
                // Disable expensive UMG menu blur so Pause/Omnitrix/Map menus never drop to 4-5 FPS
                "Slate.EnableBackgroundBlur=0",
                "r.VolumetricFog=${if (post >= 3) 1 else 0}",
                "r.MotionBlurQuality=0",
                "r.DepthOfFieldQuality=${if (bool(c, "g_dof", false)) 1 else 0}",
                "r.AmbientOcclusionLevels=${if (gfx(c, "g_ao") == 1) 1 else 0}",
                "r.BloomQuality=${if (gfx(c, "g_bloom") == 1) 1 else 0}",
                "r.MSAACount=0",
                "r.DefaultFeature.AntiAliasing=2",
                "r.AntiAliasingMethod=2",
                "r.TemporalAACurrentFrameWeight=0.2",
                "r.TemporalAASamples=4",
                "r.TemporalAAFilterSize=0.8",
                "r.DynamicShadows=0",
                "r.AllowLandscapeShadows=0",
                "r.CapsuleShadows=0",
                "r.DefaultFeature.Bloom=0",
                "r.DefaultFeature.AmbientOcclusion=0",
                "r.DefaultFeature.AmbientOcclusionStaticFraction=0",
                "r.DefaultFeature.MotionBlur=0",
                "r.DefaultFeature.LensFlare=0",
                "r.Fog=0",
                "r.Decals=0",
                "r.EmitterSpawnRateScale=0.30",
                "r.ShadowQuality=0",
                "r.Shadow.MaxResolution=0",
                "r.Shadow.MaxCSMResolution=0",
                "r.Shadow.CSM.MaxCascades=0",
                "r.Shadow.PerObject=${if (sh >= 2) 1 else 0}",
                "r.Shadow.FilterMethod=0",
                "r.Shadow.TexelsPerPixel=1.0",
                "r.Shadow.DistanceScale=${if (sh == 0) "0.5" else "0.75"}",
                "r.ContactShadows=0",
                "r.DistanceFieldShadowing=0",
                "r.ViewDistanceScale=0.55", "foliage.LODDistanceScale=0.35",
                "foliage.DensityScale=${arrayOf("0.10", "0.4", "0.7", "1.0")[fol]}",
                "grass.DensityScale=${arrayOf("0.0", "0.4", "0.8", "1.0")[fol]}",
                "r.DetailMode=${fx.coerceAtMost(2)}",
                "r.Nanite.MaxPixelsPerEdge=${intArrayOf(6, 4, 2, 1)[view]}",
                "r.MaxAnisotropy=${gfx(c, "g_aniso")}",
                "r.MipMapLODBias=0",
                "r.Tonemapper.Sharpen=0.45",
                "r.TextureStreaming=1",
                "r.Streaming.PoolSize=512",
                "r.Streaming.Boost=0.8",
                "r.Streaming.FullyLoadUsedTextures=0",
                "t.MaxFPS=$internalCap",
                "r.VSync=0"
            ).forEach { appendLine(it) }
            appendLine()
            appendLine("[/Script/Engine.TextureLODSettings]")
            listOf(
                "+TextureLODGroups=(Group=TEXTUREGROUP_World,MinLODSize=1,MaxLODSize=512,LODBias=1,MinMagFilter=aniso,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_WorldNormalMap,MinLODSize=1,MaxLODSize=512,LODBias=1,MinMagFilter=aniso,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_WorldSpecular,MinLODSize=1,MaxLODSize=512,LODBias=1,MinMagFilter=aniso,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_Terrain_Heightmap,MinLODSize=1,MaxLODSize=512,LODBias=1,MinMagFilter=linear,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_Terrain_Weightmap,MinLODSize=1,MaxLODSize=512,LODBias=1,MinMagFilter=linear,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_Effects,MinLODSize=1,MaxLODSize=256,LODBias=2,MinMagFilter=linear,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_EffectsNotFiltered,MinLODSize=1,MaxLODSize=256,LODBias=2,MinMagFilter=linear,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_Skybox,MinLODSize=1,MaxLODSize=256,LODBias=2,MinMagFilter=linear,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_Character,MinLODSize=1,MaxLODSize=1024,LODBias=0,MinMagFilter=aniso,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_CharacterNormalMap,MinLODSize=1,MaxLODSize=1024,LODBias=0,MinMagFilter=aniso,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_CharacterSpecular,MinLODSize=1,MaxLODSize=1024,LODBias=0,MinMagFilter=aniso,MipFilter=point,MipGenSettings=TMGS_SimpleAverage)",
                "+TextureLODGroups=(Group=TEXTUREGROUP_UI,MinLODSize=1,MaxLODSize=1024,LODBias=0,MinMagFilter=linear,MipFilter=point,MipGenSettings=TMGS_NoMipmaps)"
            ).forEach { appendLine(it) }
            appendLine()
            appendLine("[/Script/Engine.Engine]")
            appendLine("bSmoothFrameRate=False")
            appendLine("bUseFixedFrameRate=False")
            appendLine("MinDesiredFrameRate=10.000000")
            appendLine("MaxDeltaTime=0.250000")
            if (bool(c, "game_audio", true)) {
                appendLine()
                appendLine("[Audio]")
                appendLine("UseAudioThread=true")
                appendLine("UnfocusedVolumeMultiplier=1.0")
            }
        }
        val gus = buildString {
            appendLine("[/Script/Engine.GameUserSettings]")
            listOf("bUseVSync=False", "bUseDynamicResolution=False", "ResolutionSizeX=$w", "ResolutionSizeY=$h",
                "LastUserConfirmedResolutionSizeX=$w", "LastUserConfirmedResolutionSizeY=$h",
                "FullscreenMode=2", "LastConfirmedFullscreenMode=2", "PreferredFullscreenMode=2",
                "FrameRateLimit=${if (internalCap == 0) 0 else internalCap}.000000").forEach { appendLine(it) }
            appendLine(); appendLine("[ScalabilityGroups]")
            listOf("sg.ResolutionQuality=80", "sg.ViewDistanceQuality=$view", "sg.AntiAliasingQuality=2",
                "sg.ShadowQuality=$sh", "sg.GlobalIlluminationQuality=0", "sg.ReflectionQuality=0", "sg.PostProcessQuality=$post",
                "sg.TextureQuality=$tex", "sg.EffectsQuality=$fx", "sg.FoliageQuality=$fol", "sg.ShadingQuality=${fx.coerceAtMost(3)}",
                "sg.LandscapeQuality=1").forEach { appendLine(it) }
        }
        try {
            File(GAME_DIR, "launcher_engine.ini").writeText(engine)
            File(GAME_DIR, "launcher_gus.ini").writeText(gus)
        } catch (_: Exception) {}
    }

    // ---------------- controls ----------------
    enum class Kind { BUTTON, DPAD }

    data class Control(
        val id: String, val label: String, val icon: String, val x: Float, val y: Float, val size: Float, val kind: Kind = Kind.BUTTON,
        val vk: Int = 0, val pad: Int = 0, val mouse: Int = -1, val lt: Boolean = false, val rt: Boolean = false,
        val visible: Boolean = true, val look: Boolean = false, val accent: Int = 0xFFA8F232.toInt())

    val keyChoices: List<Pair<String, Int>> = listOf("Default" to -1, "Space" to 0x20, "Enter" to 0x0D, "Esc" to 0x1B, "Tab" to 0x09,
        "Shift" to 0x10, "Ctrl" to 0x11, "Q" to 0x51, "E" to 0x45, "R" to 0x52, "F" to 0x46, "U" to 0x55, "C" to 0x43, "V" to 0x56,
        "X" to 0x58, "Z" to 0x5A, "G" to 0x47, "1" to 0x31, "2" to 0x32, "3" to 0x33, "4" to 0x34, "5" to 0x35)

    private const val RED = 0xFFFF6B5E.toInt()
    private const val BLUE = 0xFF56C8FF.toInt()
    private const val AMBER = 0xFFFFC53D.toInt()
    private const val WHITE = 0xFFF4FBF0.toInt()

    /* Gamepad buttons follow the game's own bindings: A jump, X attack, B dodge, LT ability,
     * Y ability 2 / use, RB transform, L3 run, R3 lock on. Menu confirm/back are hooked dynamically
     * only when a menu screen is open so B never opens the pause menu in gameplay. */
    val controls: List<Control> = listOf(
        Control("MENU", "PAUSE", "pause", 0.04f, 0.085f, 0.11f, accent = WHITE),
        Control("SELECT", "SELECT", "dots", 0.43f, 0.075f, 0.095f, vk = 0x09, pad = 0x0020, accent = WHITE),
        Control("START", "START", "menu", 0.57f, 0.075f, 0.095f, vk = 0x1B, pad = 0x0010, accent = WHITE),
        Control("KEYB", "ENTER", "enter", 0.50f, 0.075f, 0.095f, vk = 0x0D, accent = WHITE),
        Control("MOUSE", "MOUSE", "cursor", 0.355f, 0.075f, 0.095f, accent = WHITE),
        Control("ATTACK", "ATTACK", "attack", 0.875f, 0.74f, 0.22f, mouse = 0, pad = 0x4000, look = true, accent = RED),
        Control("JUMP", "JUMP", "jump", 0.945f, 0.52f, 0.155f, vk = 0x20, pad = 0x1000, look = true, accent = BLUE),
        Control("DODGE", "DODGE", "dodge", 0.765f, 0.855f, 0.15f, vk = 0x11, pad = 0x2000, look = true, accent = AMBER),
        Control("HEAVY", "HEAVY", "heavy", 0.755f, 0.64f, 0.14f, mouse = 1, rt = true, look = true, accent = RED),
        Control("ABILITY", "SKILL 1", "ability", 0.82f, 0.46f, 0.14f, vk = 0x31, lt = true),
        Control("ABILITY2", "SKILL 2", "ability2", 0.93f, 0.31f, 0.135f, vk = 0x32, pad = 0x0100),
        Control("TRANS", "SWAP ALIEN", "transform", 0.815f, 0.24f, 0.135f, vk = 0x45, pad = 0x8000),
        Control("OMNITRIX", "OMNITRIX", "omni", 0.09f, 0.27f, 0.15f, vk = 0x5A, pad = 0x0200),
        Control("LOCKON", "LOCK", "lock", 0.715f, 0.49f, 0.12f, vk = 0x09, pad = 0x0080),
        Control("ULT", "ULT SKILL", "ult", 0.085f, 0.47f, 0.13f, vk = 0x10, pad = 0x0040, accent = AMBER),
        Control("USE", "USE", "use", 0.66f, 0.76f, 0.12f, vk = 0x46),
        Control("RUN", "RUN", "run", 0.20f, 0.24f, 0.125f, vk = 0x51, visible = false),
        Control("ABL3", "3", "", 0.72f, 0.30f, 0.11f, vk = 0x33, visible = false),
        Control("ABL4", "4", "", 0.64f, 0.30f, 0.11f, vk = 0x34, visible = false),
        Control("R", "R", "", 0.60f, 0.62f, 0.11f, vk = 0x52, visible = false),
        Control("DPAD", "D-PAD", "", 0.33f, 0.82f, 0.24f, Kind.DPAD, visible = false, accent = WHITE),
        Control("LB", "LB", "", 0.11f, 0.34f, 0.12f, pad = 0x0100, visible = false, accent = WHITE),
        Control("LTRIG", "LT", "", 0.11f, 0.20f, 0.12f, lt = true, visible = false, accent = WHITE),
        Control("RB", "RB", "", 0.89f, 0.23f, 0.12f, pad = 0x0200, visible = false, accent = WHITE),
        Control("RTRIG", "RT", "", 0.92f, 0.10f, 0.12f, rt = true, visible = false, accent = WHITE),
        Control("PA", "A", "", 0.885f, 0.80f, 0.15f, vk = 0x20, pad = 0x1000, visible = false, look = true, accent = 0xFF7BE04B.toInt()),
        Control("PB", "B", "", 0.955f, 0.64f, 0.15f, vk = 0, pad = 0x2000, visible = false, look = true, accent = RED),
        Control("PX", "X", "", 0.815f, 0.64f, 0.15f, mouse = 0, pad = 0x4000, visible = false, look = true, accent = BLUE),
        Control("PY", "Y", "", 0.885f, 0.48f, 0.15f, vk = 0x46, pad = 0x8000, visible = false, look = true, accent = AMBER),
        Control("L3", "L3", "", 0.24f, 0.44f, 0.11f, vk = 0x10, pad = 0x0040, visible = false, accent = WHITE),
        Control("R3", "R3", "", 0.70f, 0.90f, 0.11f, vk = 0x09, pad = 0x0080, visible = false, accent = WHITE))

    class Layout(var x: Float, var y: Float, var size: Float, var visible: Boolean, var key: Int)

    val layoutPresets = listOf("Galvan", "Classic", "Compact", "Big", "Gamepad")
    val styleNames = listOf("Galvan", "Orb", "Glass", "Clear")

    private fun presetLayout(preset: Int, d: Control): Layout {
        var x = d.x; var y = d.y; var s = d.size; var v = d.visible
        val system = d.id == "MENU" || d.id == "SELECT" || d.id == "START" || d.id == "MOUSE" || d.id == "KEYB"
        when (preset) {
            1 -> {
                val p = mapOf("OMNITRIX" to (0.64f to 0.90f), "LOCKON" to (0.93f to 0.13f), "ULT" to (0.30f to 0.88f),
                    "USE" to (0.55f to 0.90f), "HEAVY" to (0.76f to 0.66f), "ABILITY" to (0.85f to 0.49f))
                p[d.id]?.let { x = it.first; y = it.second }
            }
            2 -> { if (!system) s *= 0.82f; if (d.id in listOf("HEAVY", "USE", "LOCKON")) v = false }
            3 -> { if (!system) s *= 1.16f; if (d.id in listOf("HEAVY", "USE")) v = false }
            4 -> {
                v = d.id in listOf("MENU", "MOUSE", "SELECT", "START", "DPAD", "LB", "LTRIG", "RB", "RTRIG", "PA", "PB", "PX", "PY", "L3", "R3")
                if (d.id == "DPAD") { x = 0.33f; y = 0.80f }
            }
        }
        return Layout(x, y, s, v, -1)
    }

    fun layout(c: Context, d: Control): Layout {
        ensureV71Defaults(c)
        val preset = int(c, "layout_preset", 4)
        val base = presetLayout(preset, d)
        val p = prefs(c)
        val k = "m${preset}_${d.id}_"
        return Layout(p.getFloat(k + "x", base.x), p.getFloat(k + "y", base.y), p.getFloat(k + "s", base.size),
            p.getBoolean(k + "v", base.visible), p.getInt(k + "k", base.key))
    }

    fun saveLayout(c: Context, id: String, l: Layout) {
        val k = "m${int(c, "layout_preset", 4)}_${id}_"
        prefs(c).edit().putFloat(k + "x", l.x).putFloat(k + "y", l.y).putFloat(k + "s", l.size)
            .putBoolean(k + "v", l.visible).putInt(k + "k", l.key).apply()
    }

    fun resetLayout(c: Context) {
        val prefix = "m${int(c, "layout_preset", 4)}_"
        val e = prefs(c).edit()
        prefs(c).all.keys.filter { it.startsWith(prefix) }.forEach { e.remove(it) }
        e.apply()
    }
}
