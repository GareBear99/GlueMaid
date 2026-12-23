"""Shared GlueMaid factory-preset table for the measurement tools.

Single source of truth, imported by measure_gluemaid.py,
measure_dsp_fixes.py, measure_alias_cap.py and check_plugin.py so
the tools can never drift apart (or from the plug-in) by carrying
private copies. Values mirror GlueMaidAudioProcessor::getPresets()
in GlueMaidJUCE/Source/PluginProcessor.cpp, in pedalboard parameter
names. Every preset sets every parameter explicitly -- including
range_db=-70 (FULL) and feedback=False -- so a render never depends
on whatever a previous render left set on a reused instance.
"""

PRESETS = {
    "Init":            dict(glue=40, punch=True,  soft=False, sc_hp_hz=90,  mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Gentle Cohesion": dict(glue=25, punch=False, soft=True,  sc_hp_hz=70,  mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Mix Bus Glue":    dict(glue=45, punch=True,  soft=False, sc_hp_hz=100, mix=100, output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Drum Bus Tight":  dict(glue=60, punch=True,  soft=False, sc_hp_hz=120, mix=85,  output_db=0, clip=True,  smart_glue=True,  crush=False, range_db=-70, feedback=False),
    "Dark / Heavy Bus": dict(glue=55, punch=True, soft=False, sc_hp_hz=110, mix=90,  output_db=0, clip=True,  smart_glue=True,  crush=True,  range_db=-70, feedback=False),
    "Parallel Smash":  dict(glue=85, punch=True,  soft=False, sc_hp_hz=90,  mix=35,  output_db=0, clip=True,  smart_glue=True,  crush=True,  range_db=-70, feedback=False),
    "Soft Vintage":    dict(glue=50, punch=False, soft=True,  sc_hp_hz=60,  mix=100, output_db=0, clip=False, smart_glue=False, crush=False, range_db=-70, feedback=False),
}

# Ceiling-drive condition (PAPER 4.11): Glue 0, Smart Glue off,
# Output +12 dB into the Clip ceiling. Every parameter is set
# explicitly, at the plug-in defaults where the condition does not
# move it, so the render is fully determined by this table.
DRIVE = dict(glue=0, punch=True, soft=False, sc_hp_hz=90, mix=100.0,
             output_db=12.0, clip=True, smart_glue=False, crush=False,
             range_db=-70, feedback=False)
