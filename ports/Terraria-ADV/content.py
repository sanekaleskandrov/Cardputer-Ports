"""IDs in the source game, display names, and compact local item codes."""
tiles='Air Dirt Rock Grass Copper Iron Silver Gold Sand Snow Ice Mud Jungle Purple Evil Ash Hellstone Brick Timber Clay Cloud Obsidian Temple Sandstone Mushroom CorruptGlass CactusBlock Trunk Leaves Plant Flower Shroom Torch Platform Chest Pot Life Bench Furnace Anvil Door OpenDoor Table Chair Bed Rope Bottle Water Lava Honey Web Vine Crystal Cactus Altar Orb Spike Camp Grave Sapling Star Drop'.split()
tiles.append('HellForge')
items=[
('Empty',0,'Empty','Пусто'),('CopperSword',3507,'Copper shortsword','Медный кинжал'),('CopperPick',3509,'Copper pickaxe','Медная кирка'),
('CopperAxe',3506,'Copper axe','Медный топор'),('Wood',9,'Wood','Древесина'),('Soil',2,'Dirt','Земля'),('Stone',3,'Stone','Камень'),
('Torches',8,'Torch','Факел'),('Gel',23,'Gel','Гель'),('Mushrooms',5,'Mushroom','Гриб'),('Heal',28,'Lesser healing potion','Малое зелье лечения'),
('Potions',188,'Healing potion','Зелье лечения'),('Hearts',29,'Life crystal','Кристалл жизни'),('Stars',75,'Fallen star','Упавшая звезда'),
('Mana',109,'Mana crystal','Кристалл маны'),('Arrows',40,'Wooden arrow','Деревянная стрела'),('FireArrows',41,'Flaming arrow','Огненная стрела'),
('WoodBow',39,'Wooden bow','Деревянный лук'),('WoodSword',24,'Wooden sword','Деревянный меч'),('Planks',94,'Wood platform','Платформа'),
('Wall',93,'Wood wall','Деревянная стена'),('Work',36,'Work bench','Верстак'),('Doors',25,'Wooden door','Дверь'),('Chairs',34,'Wooden chair','Стул'),
('Tables',32,'Wooden table','Стол'),('Smelter',33,'Furnace','Печь'),('Forge',35,'Iron anvil','Наковальня'),('Ropes',965,'Rope','Веревка'),
('WoodHammer',196,'Wooden hammer','Деревянный молот'),('Fire',1133,'Campfire','Костер'),('Beds',224,'Bed','Кровать'),('Silk',225,'Silk','Шелк'),
('Cobweb',150,'Cobweb','Паутина'),('Acorn',27,'Acorn','Желудь'),('Bottles',31,'Bottle','Бутылка'),('SandItem',169,'Sand','Песок'),
('Glass',170,'Glass','Стекло'),('SnowItem',593,'Snow','Снег'),('IceItem',664,'Ice','Лед'),('MudItem',176,'Mud','Грязь'),
('CuOre',12,'Copper ore','Медная руда'),('FeOre',11,'Iron ore','Железная руда'),('AgOre',14,'Silver ore','Серебряная руда'),('AuOre',13,'Gold ore','Золотая руда'),
('CuBar',20,'Copper bar','Медный слиток'),('FeBar',22,'Iron bar','Железный слиток'),('AgBar',21,'Silver bar','Серебряный слиток'),('AuBar',19,'Gold bar','Золотой слиток'),
('IronPick',1,'Iron pickaxe','Железная кирка'),('SilverPick',3515,'Silver pickaxe','Серебряная кирка'),('GoldPick',3503,'Gold pickaxe','Золотая кирка'),
('IronSword',4,'Iron broadsword','Железный меч'),('SilverSword',3514,'Silver broadsword','Серебряный меч'),('GoldSword',3502,'Gold broadsword','Золотой меч'),
('IronAxe',10,'Iron axe','Железный топор'),('GoldBow',3504,'Gold bow','Золотой лук'),('IronHelm',89,'Iron helmet','Железный шлем'),
('IronMail',81,'Iron chainmail','Кольчуга'),('IronLegs',77,'Iron greaves','Железные поножи'),('GoldHelm',90,'Gold helmet','Золотой шлем'),
('GoldMail',83,'Gold chainmail','Золотая кольчуга'),('GoldLegs',79,'Gold greaves','Золотые поножи'),('Lens',38,'Lens','Линза'),('Eye',43,'Suspicious looking eye','Подозрительный глаз'),
('DemonOre',56,'Demonite ore','Демонитовая руда'),('DemonBar',57,'Demonite bar','Демонитовый слиток'),('Scales',86,'Shadow scale','Теневая чешуйка'),
('Rot',68,'Rotten chunk','Гниющий кусок'),('Worm',70,'Worm food','Корм для червя'),('NightPick',103,'Nightmare pickaxe','Кошмарная кирка'),
('Bane',46,'Lights Bane','Погибель света'),('DemonBow',44,'Demon bow','Демонический лук'),('Ruby',178,'Ruby','Рубин'),('Diamond',182,'Diamond','Алмаз'),
('Crown',560,'Slime crown','Корона слизня'),('Bee',1131,'Abeemination','Пчелиная масса'),('Stinger',209,'Stinger','Жало'),
('Vines',210,'Vine','Лоза'),('Spores',331,'Jungle spores','Споры джунглей'),('Blade',190,'Blade of grass','Травяной клинок'),
('BeeGun',1121,'Bee gun','Пчеломет'),('Skull',193,'Obsidian skull','Обсидиановый череп'),('ObsidianItem',173,'Obsidian','Обсидиан'),
('HellOre',174,'Hellstone','Адский камень'),('HellBar',175,'Hellstone bar','Адский слиток'),('FireSword',121,'Volcano','Вулкан'),
('MoltenPick',122,'Molten pickaxe','Литая кирка'),('MoltenBow',120,'Molten fury','Расплавленная ярость'),('Doll',267,'Guide voodoo doll','Кукла вуду гида'),
('Edge',273,'Nights edge','Грань ночи'),('Muramasa',155,'Muramasa','Мурамаса'),('MagicMirror',50,'Magic mirror','Волшебное зеркало'),
('Hermes',54,'Hermes boots','Сапоги Гермеса'),('CloudJar',53,'Cloud in a bottle','Облако в бутылке'),('Band',49,'Band of regeneration','Кольцо регенерации'),
('Recall',2350,'Recall potion','Зелье возврата'),('Bomb',166,'Bomb','Бомба'),('Dynamite',167,'Dynamite','Динамит'),('Grenade',168,'Grenade','Граната'),
('StarFury',65,'Starfury','Звездная ярость'),('Hook',84,'Grappling hook','Крюк-кошка'),('Candle',105,'Water candle','Водяная свеча'),
('Coin',71,'Copper coins','Медные монеты'),('Gun',164,'Handgun','Пистолет'),('Ammo',97,'Musket ball','Мушкетная пуля'),('Wand',112,'Flower of fire','Огненный цветок'),
('ManaPot',110,'Mana potion','Зелье маны'),('SunBlade',674,'True Nights Edge','Истинная грань ночи'),('Pwn',367,'Pwnhammer','Святой молот'),
('Laser',434,'Laser rifle','Лазерная винтовка'),('Soul',520,'Soul of light','Душа света'),('MechEye',544,'Mechanical eye','Механический глаз'),
('Wings',493,'Angel wings','Крылья ангела'),('CactusItem',276,'Cactus','Кактус'),('ClayItem',133,'Clay','Глина'),('AshItem',172,'Ash','Пепел'),
('BrickItem',129,'Gray brick','Серый кирпич'),('Vault',48,'Chest','Сундук'),('StarCannon',197,'Star cannon','Звездная пушка'),
('NightOwl',299,'Night owl potion','Зелье ночной совы'),('Skin',292,'Ironskin potion','Зелье железной кожи'),('Regen',289,'Regeneration potion','Зелье регенерации'),
('GelMount',2430,'Slimy saddle','Слизистое седло'),('GrassSeed',62,'Grass seeds','Семена травы'),('ManaFlower',555,'Mana flower','Цветок маны')]
corrected=dict(Fire=966,Bee=1133,GoldPick=3521,GoldSword=3520,GoldBow=3516,IronHelm=90,GoldHelm=92,
               Laser=514,ManaPot=189,SunBlade=675,Candle=148)
items=[(k,corrected.get(k,i),en,ru) for k,i,en,ru in items]
music=[6,1,2,3,4,5,7,8,12,13,14,15,17,21,22,23,36,46,24,25,26,27,28,30,32,34,37,38,39,40]
sounds='Menu_Tick Menu_Open Menu_Close Jump Dig_0 Dig_1 Dig_2 Grass Tink_0 Tink_1 Grab Player_Hit_0 Player_Hit_1 Player_Killed NPC_Hit_1 NPC_Killed_1 Item_1 Item_5 Item_3 Item_4 Item_10 Roar_2 Door_Opened Door_Closed Shatter Coins Splash_0 Drown Zombie_0 Unlock Double_Jump Item_14 Item_8 Item_11'.split()
