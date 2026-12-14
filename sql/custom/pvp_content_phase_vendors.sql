-- Custom world DB patch for PvP ContentPhase vendor gating (siactive/mangos-classic)
-- Paired with World::IsVendorItemUnlockedByContentPhase (ContentPhase 1..4):
--   1) Adds the 96 original Patch 1.4 Rank 7-10 rare PvP armor pieces (ilvl 63, req lvl 58)
--      to Captain Dirgehammer (12777, Alliance) and Lady Palanseer (12792, Horde).
--      Phases 1-3 display these original sets; Phase 4 automatically swaps them to the
--      revamped Patch 1.11 sets (228xx/232xx/233xx, ilvl 66-71).
--   2) Removes 9 unused Alliance-Shaman Highlander's Mail items (0 rep requirement in
--      ClassicDB 1.12.1) from Samuel Hawke (15127, Arathi Basin Alliance Supply Officer).
--
-- Idempotent: safe to re-run against classicmangos.

-- 1a. Alliance original Patch 1.4 Rank 7-10 rare PvP sets -> 12777 Captain Dirgehammer (48 items)
INSERT IGNORE INTO `npc_vendor` (`entry`, `item`, `maxcount`, `incrtime`, `slot`, `condition_id`, `comments`) VALUES
-- Mage (Silk)
(12777, 16369, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Silk Boots'),
(12777, 16391, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Silk Gloves'),
(12777, 16413, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Silk Raiment'),
(12777, 16414, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Silk Leggings'),
(12777, 16416, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Crown'),
(12777, 16415, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Silk Spaulders'),
-- Rogue (Leather)
(12777, 16392, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Leather Boots'),
(12777, 16396, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Leather Gauntlets'),
(12777, 16417, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Leather Armor'),
(12777, 16419, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Leather Legguards'),
(12777, 16418, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Leather Veil'),
(12777, 16420, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Leather Spaulders'),
-- Druid (Dragonhide)
(12777, 16393, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Dragonhide Footwraps'),
(12777, 16397, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Dragonhide Gloves'),
(12777, 16421, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Dragonhide Tunic'),
(12777, 16422, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Dragonhide Leggings'),
(12777, 16424, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Dragonhide Shroud'),
(12777, 16423, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Dragonhide Epaulets'),
-- Hunter (Chain)
(12777, 16401, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Chain Boots'),
(12777, 16403, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Chain Gauntlets'),
(12777, 16425, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Chain Hauberk'),
(12777, 16426, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Chain Leggings'),
(12777, 16428, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Chain Helmet'),
(12777, 16427, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Chain Pauldrons'),
-- Warrior (Plate)
(12777, 16405, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Plate Boots'),
(12777, 16406, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Plate Gauntlets'),
(12777, 16430, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Plate Chestguard'),
(12777, 16431, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Plate Leggings'),
(12777, 16429, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Plate Helm'),
(12777, 16432, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Plate Pauldrons'),
-- Paladin (Lamellar)
(12777, 16409, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Lamellar Sabatons'),
(12777, 16410, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Lamellar Gauntlets'),
(12777, 16433, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Lamellar Breastplate'),
(12777, 16435, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Lamellar Leggings'),
(12777, 16434, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Lamellar Headguard'),
(12777, 16436, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Lamellar Shoulders'),
-- Warlock (Dreadweave)
(12777, 17562, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Dreadweave Boots'),
(12777, 17564, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Dreadweave Gloves'),
(12777, 17568, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Dreadweave Robe'),
(12777, 17567, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Dreadweave Leggings'),
(12777, 17566, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Headguard'),
(12777, 17569, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Dreadweave Mantle'),
-- Priest (Satin)
(12777, 17594, 0, 0, 1, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Satin Boots'),
(12777, 17596, 0, 0, 2, 0, 'Patch 1.4 R7 - Knight-Lieutenant''s Satin Gloves'),
(12777, 17600, 0, 0, 3, 0, 'Patch 1.4 R8 - Knight-Captain''s Satin Robes'),
(12777, 17599, 0, 0, 4, 0, 'Patch 1.4 R8 - Knight-Captain''s Satin Leggings'),
(12777, 17598, 0, 0, 5, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Diadem'),
(12777, 17601, 0, 0, 6, 0, 'Patch 1.4 R10 - Lieutenant Commander''s Satin Amice');

-- 1b. Horde original Patch 1.4 Rank 7-10 rare PvP sets -> 12792 Lady Palanseer (48 items)
INSERT IGNORE INTO `npc_vendor` (`entry`, `item`, `maxcount`, `incrtime`, `slot`, `condition_id`, `comments`) VALUES
-- Mage (Silk)
(12792, 16485, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Silk Footwraps'),
(12792, 16487, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Silk Gloves'),
(12792, 16491, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Silk Robes'),
(12792, 16490, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Silk Pants'),
(12792, 16489, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Silk Hood'),
(12792, 16492, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Silk Shoulderpads'),
-- Druid (Dragonhide)
(12792, 16494, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Dragonhide Boots'),
(12792, 16496, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Dragonhide Gauntlets'),
(12792, 16504, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Dragonhide Breastplate'),
(12792, 16502, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Dragonhide Trousers'),
(12792, 16503, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Dragonhide Helm'),
(12792, 16501, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Dragonhide Spaulders'),
-- Rogue (Leather)
(12792, 16498, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Leather Treads'),
(12792, 16499, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Leather Vices'),
(12792, 16505, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Leather Hauberk'),
(12792, 16508, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Leather Leggings'),
(12792, 16506, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Leather Headguard'),
(12792, 16507, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Leather Mantle'),
-- Warrior (Plate)
(12792, 16509, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Plate Boots'),
(12792, 16510, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Plate Gloves'),
(12792, 16513, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Plate Armor'),
(12792, 16515, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Plate Legguards'),
(12792, 16514, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Plate Headguard'),
(12792, 16516, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Plate Pauldrons'),
-- Shaman (Mail)
(12792, 16518, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Mail Walkers'),
(12792, 16519, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Mail Grips'),
(12792, 16522, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Mail Chestpiece'),
(12792, 16523, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Mail Leggings'),
(12792, 16521, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Mail Helm'),
(12792, 16524, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Mail Shoulders'),
-- Hunter (Chain)
(12792, 16531, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Chain Boots'),
(12792, 16530, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Chain Gauntlets'),
(12792, 16525, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Chain Breastplate'),
(12792, 16527, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Chain Leggings'),
(12792, 16526, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Chain Headguard'),
(12792, 16528, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Chain Pauldrons'),
-- Warlock (Dreadweave)
(12792, 17576, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Dreadweave Boots'),
(12792, 17577, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Dreadweave Gloves'),
(12792, 17572, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Dreadweave Robe'),
(12792, 17571, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Dreadweave Leggings'),
(12792, 17570, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Dreadweave Hood'),
(12792, 17573, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Dreadweave Shoulders'),
-- Priest (Satin)
(12792, 17616, 0, 0, 1, 0, 'Patch 1.4 R7 - Blood Guard''s Satin Boots'),
(12792, 17617, 0, 0, 2, 0, 'Patch 1.4 R7 - Blood Guard''s Satin Gloves'),
(12792, 17612, 0, 0, 3, 0, 'Patch 1.4 R8 - Legionnaire''s Satin Vestments'),
(12792, 17611, 0, 0, 4, 0, 'Patch 1.4 R8 - Legionnaire''s Satin Trousers'),
(12792, 17610, 0, 0, 5, 0, 'Patch 1.4 R10 - Champion''s Satin Cowl'),
(12792, 17613, 0, 0, 6, 0, 'Patch 1.4 R10 - Champion''s Satin Shoulderpads');

-- 2. Remove 9 unused Alliance-Shaman Highlander's Mail items (0 rep requirement in ClassicDB 1.12.1)
--    from Samuel Hawke (15127, AB Alliance Supply Officer).
DELETE FROM `npc_vendor`
WHERE `entry` = 15127
  AND `item` IN (20044, 20051, 20056, 20118, 20119, 20120, 20121, 20122, 20123);
