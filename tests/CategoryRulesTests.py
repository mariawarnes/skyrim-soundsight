"""Regression checks for filename-rule precedence and conservative fallbacks."""
import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('index_sounds', Path(__file__).resolve().parents[1] / 'scripts/Index-Sounds.py')
rules = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rules)

class CategoryRulesTests(unittest.TestCase):
    def test_creature_groups_and_action_priority(self):
        families={'draugr':'Undead','skeleton':'Undead','dragonpriest':'Undead',
                  'atronachfrost':'Daedra','falmer':'Humanoid','hagraven':'Humanoid',
                  'dwarvenspider':'Construct','giant':'Giant','spriggan':'Nature',
                  'wisp':'Spirit','witchlight':'Spirit','troll':'Creature','wolf':'Creature'}
        for family,expected in families.items():
            with self.subTest(family=family):
                self.assertEqual(rules.classify(f'sound/fx/npc/{family}/attack/npc_{family}_attack_01.wav'),(expected,True))
                self.assertEqual(rules.classify(f'sound/fx/npc/{family}/idle/npc_{family}_idle_01.wav'),(expected,False))
                self.assertEqual(rules.classify(f'sound/fx/npc/{family}/foot/npc_{family}_foot_01.wav'),('Footstep',False))
        self.assertEqual(rules.classify('sound/voice/skyrim.esm/crdraugrvoice/dialoguedraugr__0004c59e_1.fuz'),('Undead',False))
        self.assertEqual(rules.classify('sound/fx/npc/spiderfrostbite/attack/giant/a/npc_spiderfrostbitegiant_attack_a_01.wav'),('Creature',True))
        self.assertEqual(rules.classify('sound/fx/wpn/impact/blade/fleshdraugr/wpn_impact_blade_fleshdraugr_01.wav'),('Weapon',True))
        self.assertEqual(rules.CATEGORIES.index('Ignored'),17)

    def test_stock_bow_flight_and_pull(self):
        for path in [r'sound\fx\wpn\bow\pull\wpn_bow_pull_01_lpm.wav',
                     r'sound\fx\wpn\bow\nock\wpn_bow_nock_01.wav',
                     r'sound\fx\wpn\bow\projectile\wpn_bow_projectile_02.wav',
                     r'sound\fx\wpn\impact\arrow\stick\wpn_impact_arrow_stick_01.wav']:
            self.assertEqual(rules.classify(path), ('Bow', True))

    def test_stock_dungeon_sounds(self):
        for path in [r'sound\fx\npc\skeever\foot\walk\front\npc_skeever_foot_front_01.wav',
                     r'sound\fx\npc\spiderfrostbite\foot\giant\l\npc_spiderfrostbitegiant_foot_01.wav']:
            self.assertEqual(rules.classify(path), ('Footstep', False))
        for path in [r'sound\fx\npc\draugr\aware\npc_draugr_aware_01.wav',
                     r'sound\fx\npc\draugr\alcoveexit\a\npc_draugr_alcoveexit_a_01.wav']:
            self.assertEqual(rules.classify(path), ('Undead', True))
        self.assertEqual(rules.classify(r'sound\fx\npc\draugr\consciouslp\npc_draugr_conscious_01_lp.wav'), ('Undead', False))
        self.assertEqual(rules.classify(r'sound\fx\npc\draugr\death\npc_draugr_death_01.wav'), ('Undead', False))

    def test_active_frost_magic_not_equipped_idle(self):
        for path in [r'sound\fx\mag\frostbite\mag_frostbite_fire_lpm.wav',
                     r'sound\fx\mag\icicle\mag_icicle_charge.wav',
                     r'sound\fx\mag\frostbite\wallnode\mag_frost_wallnode_01_lp.wav',
                     r'sound\fx\mag\cloak\mag_cloakfrost_lp.wav',
                     r'sound\fx\mag\illusion\releaseaimed\mag_illusion_release_aimed_01.wav']:
            self.assertEqual(rules.classify(path), ('Spell', True))
        for path in [r'sound\fx\mag\icicle\mag_icicles_ready_lp.wav',
                     r'sound\fx\mag\frostbite\mag_frostbite_drawsheathe_lpm.wav']:
            self.assertEqual(rules.classify(path), ('Unknown', False))

    def test_player_footsteps_and_landings_are_excluded(self):
        for path in [r'sound\fx\fst\player\stone\run\fst_player_stone_run_01.wav',
                     r'sound\fx\fst\player\stone\jumpdown\fst_player_stone_jumpdown_01.wav',
                     r'sound\fx\dlc02\fst\player\ash\jumpdown\fst_player_ash_jumpdown_01.wav']:
            self.assertEqual(rules.classify(path), ('Ignored', False))
        self.assertEqual(rules.classify(r'sound\fx\fst\npc\stone\jumpdown\fst_stone_jumpdown_01.wav'), ('Footstep', False))

    def test_dragon_and_active_magic_coverage(self):
        self.assertEqual(rules.classify(r'sound\fx\npc\dragon\flightroar\distant\npc_dragon_flightroar_distant_01.wav'), ('Dragon', True))
        self.assertEqual(rules.classify(r'sound\fx\npc\dragon\flyby\npc_dragon_flyby_01.wav'), ('Dragon', True))
        self.assertEqual(rules.classify(r'sound\fx\npc\dragonfly\npc_dragonfly_buzz_lp.wav'), ('Unknown', False))
        self.assertEqual(rules.classify(r'sound\fx\mag\flames\mag_flames_fire_lp.wav'), ('Spell', True))
        self.assertEqual(rules.classify(r'sound\fx\mag\firebolt\mag_firebolt_projectile.wav'), ('Spell', True))

    def test_precedence(self):
        cases = {
            r'sound\fx\trap\fire\trap_fire_jet.wav': ('Fire', True),
            r'sound\fx\npc\horse\foot\horse_foot_walk.wav': ('Hoof', False),
            r'sound\fx\npc\dragon\wing\dragon_wing.wav': ('Dragon', True),
            r'sound\fx\npc\wolf\foot\wolf_foot.wav': ('Footstep', False),
            r'sound\fx\wpn\bow\wpn_bow_draw.wav': ('Bow', True),
            r'sound\fx\wpn\sword\wpn_swing.wav': ('Weapon', True),
            r'sound\fx\mag\shout\shout_cast.wav': ('Shout', True),
            r'sound\fx\mag\fire\fire_cast.wav': ('Spell', True),
            r'sound\fx\river\river_splash.wav': ('Splash', False),
        }
        for path, expected in cases.items():
            with self.subTest(path=path):
                self.assertEqual(rules.classify(path), expected)

    def test_named_speech_and_creature_context(self):
        self.assertEqual(rules.classify(r'sound\voice\skyrim.esm\male\combat_taunt.fuz'), ('Speech', True))
        self.assertEqual(rules.classify(r'sound\voice\skyrim.esm\male\greeting.fuz'), ('Speech', False))
        self.assertEqual(rules.classify(r'sound\fx\npc\wolf\idle\wolf_idle.wav'), ('Creature', False))
        self.assertEqual(rules.classify(r'sound\fx\npc\wolf\search\wolf_search.wav'), ('Creature', True))
        self.assertEqual(rules.classify(r'sound\fx\npc\wolf\attack\a\npc_wolf_attack_a_01.wav'), ('Creature', True))
        self.assertEqual(rules.classify(r'sound\fx\npc\wolf\attackpower\npc_wolf_attackpower_01.wav'), ('Creature', True))
        self.assertEqual(rules.classify(r'sound\fx\npc\wolf\howl\npc_wolf_howl_01.wav'), ('Creature', False))

    def test_unknown_and_music(self):
        self.assertEqual(rules.classify(r'music\combat.wav'), ('Unknown', False))
        self.assertEqual(rules.classify(r'sound\fx\unidentified.wav'), ('Unknown', False))
        self.assertEqual(rules.classify(r'sound\fx\wpn\sword\equip.wav'), ('Unknown', False))

    def test_inactive_bow_and_ambient_door_words(self):
        self.assertEqual(rules.classify(r'sound\fx\wpn\bow\wpn_bow_equip.wav'), ('Ignored', False))
        self.assertEqual(rules.classify(r'sound\fx\wpn\crossbow\wpn_crossbow_aim_01.wav'), ('Ignored', False))
        self.assertEqual(rules.classify(r'sound\fx\amb\outdoor_wind.wav'), ('Unknown', False))
        self.assertEqual(rules.classify(r'sound\fx\door\door_wind_lp.wav'), ('Unknown', False))
        self.assertEqual(rules.classify(r'sound\fx\drs\cave\cave_door_open.wav'), ('Door', False))

if __name__ == '__main__':
    unittest.main()
