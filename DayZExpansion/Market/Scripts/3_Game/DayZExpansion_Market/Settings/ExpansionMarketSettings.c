/**
 * ExpansionMarketSettings.c
 *
 * DayZ Expansion Mod
 * www.dayzexpansion.com
 * © 2022 DayZ Expansion Mod Team
 *
 * This work is licensed under the Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International License.
 * To view a copy of this license, visit http://creativecommons.org/licenses/by-nc-nd/4.0/.
 *
*/

/**@class		ExpansionMarketSettingsBase
 * @brief		Market settings base class
 **/
class ExpansionMarketSettingsBase: ExpansionSettingBase
{
	bool MarketSystemEnabled = true;
	
	autoptr array<ref ExpansionMarketNetworkCategory> NetworkCategories;
	string CurrencyIcon;
	bool ATMSystemEnabled = true;
	int MaxDepositMoney = 100000;
	int DefaultDepositMoney = 0;
	bool ATMPlayerTransferEnabled = true;
	bool ATMPartyLockerEnabled = true;
	int MaxPartyDepositMoney = 100000;
}

/**@class		ExpansionMarketSettingsV1
 * @brief		Market settings v1 class
 **/
class ExpansionMarketSettingsV1: ExpansionMarketSettingsBase
{
	autoptr array<vector> LandSpawnPositions;
	autoptr array<vector> AirSpawnPositions;
	autoptr array<vector> WaterSpawnPositions;
}

/**@class		ExpansionMarketSettingsBaseV2
 * @brief		Market settings v2 (and v3) base class
 **/
class ExpansionMarketSettingsBaseV2: ExpansionMarketSettingsBase
{
	float SellPricePercent;

	autoptr array<ref ExpansionMarketSpawnPositionV1> LandSpawnPositions;
	autoptr array<ref ExpansionMarketSpawnPositionV1> AirSpawnPositions;
	autoptr array<ref ExpansionMarketSpawnPositionV1> WaterSpawnPositions;
}

/**@class		ExpansionMarketSettingsV2
 * @brief		Market settings v2 class
 **/
class ExpansionMarketSettingsV2: ExpansionMarketSettingsBaseV2
{
	ref ExpansionMarketMenuColorsV2 MarketMenuColors;
}

/**@class		ExpansionMarketSettingsV3
 * @brief		Market settings v3 class
 **/
class ExpansionMarketSettingsV3: ExpansionMarketSettingsBaseV2
{
	bool UseWholeMapForATMPlayerList;
	ref ExpansionMarketMenuColors MarketMenuColors;
}

/**@class		ExpansionMarketSettings
 * @brief		Market settings class
 **/
class ExpansionMarketSettings: ExpansionMarketSettingsBase
{
	static const int VERSION = 17;

	bool UseWholeMapForATMPlayerList;
	float SellPricePercent;
	int NetworkBatchSize;

	float MaxVehicleDistanceToTrader;
	float MaxLargeVehicleDistanceToTrader;
	autoptr TStringArray LargeVehicles;
	autoptr array<ref ExpansionMarketSpawnPosition> LandSpawnPositions;
	autoptr array<ref ExpansionMarketSpawnPosition> AirSpawnPositions;
	autoptr array<ref ExpansionMarketSpawnPosition> WaterSpawnPositions;

	ref ExpansionMarketMenuColors MarketMenuColors;
	
	autoptr TStringArray Currencies;

	autoptr TStringArray VehicleKeys;
	
	float MaxSZVehicleParkingTime;
	int SZVehicleParkingTicketFine;
	bool SZVehicleParkingFineUseKey;
	
	autoptr array<ref ExpansionMarketSpawnPosition> TrainSpawnPositions;

	bool DisallowUnpersisted;

	bool DisableClientSellTransactionDetails;
	
	[NonSerialized()]
	protected autoptr map<int, ref ExpansionMarketCategory> m_Categories;
	[NonSerialized()]
	protected autoptr array<ref ExpansionMarketTraderZone> m_TraderZones;
	[NonSerialized()]
	protected autoptr array<ref ExpansionMarketTrader> m_Traders;
	[NonSerialized()]
	private bool m_IsLoaded;
	
	[NonSerialized()]
	bool m_GetItemDeprecationCheck;

	// ------------------------------------------------------------
	void ExpansionMarketSettings()
	{
		//TraderPrint("ExpansionMarketSettings - Start");
		
		LargeVehicles = new TStringArray;
		LandSpawnPositions = new array<ref ExpansionMarketSpawnPosition>;
		AirSpawnPositions = new array<ref ExpansionMarketSpawnPosition>;
		WaterSpawnPositions = new array<ref ExpansionMarketSpawnPosition>;
		NetworkCategories = new array<ref ExpansionMarketNetworkCategory>;
		MarketMenuColors = new ExpansionMarketMenuColors;
		
		m_Categories = new map<int, ref ExpansionMarketCategory>;
		m_TraderZones = new array<ref ExpansionMarketTraderZone>;	
		m_Traders = new array<ref ExpansionMarketTrader>;

		Currencies = new TStringArray;
		VehicleKeys = new TStringArray;
		
		#ifdef HypeTrain
		TrainSpawnPositions = new array<ref ExpansionMarketSpawnPosition>;
		#endif
		
		//TraderPrint("ExpansionMarketSettings - End");
	}

	// ------------------------------------------------------------
	protected void LoadCategories()
	{
		//TraderPrint("LoadCategories - Start");
		
		if (!MarketSystemEnabled && !ATMSystemEnabled)
			return;

		array< string > files = ExpansionStatic.FindFilesInLocation(EXPANSION_MARKET_FOLDER, ".json", true);

		if (!files.Count())
		{
			EXPrint("[ExpansionMarketSettings] No existing market category setting files at:" + EXPANSION_MARKET_FOLDER + ". Creating defaults!");
			
			ExpansionStatic.MakeDirectoryRecursive(EXPANSION_MARKET_FOLDER);
			DefaultCategories();
			return;
		}

		foreach (string fileName : files)
		{
			//! Strip '.json' extension
			fileName = fileName.Substring(0, fileName.Length() - 5);

			auto category = ExpansionMarketCategory.Load(fileName);
			if (!category)
				continue;

			TraderPrint("LoadCategories - Adding category ID " + category.CategoryID + " (" + category.m_FileName + ")");
			m_Categories.Insert(category.CategoryID, category);

			NetworkCategories.Insert(new ExpansionMarketNetworkCategory(category));
		}

		ExpansionMarketCategory.AddDefaultAttachments();
		ExpansionMarketCategory.CreateStaticNetworkRepresentations();

		//TraderPrint("LoadCategories - End");
	}
	
	// ------------------------------------------------------------
	protected void LoadTraderZones()
	{
		//TraderPrint("LoadTraderZones - Start");
		
		if (!MarketSystemEnabled)
			return;

		//! Move existing files over from old location in $profile to new location in $mission
		string folderNameOld = EXPANSION_FOLDER + "TraderZones\\";
		if (FileExist(folderNameOld))
			MoveSettings(folderNameOld, EXPANSION_TRADER_ZONES_FOLDER);

		array<string > files = ExpansionStatic.FindFilesInLocation(EXPANSION_TRADER_ZONES_FOLDER, ".json", true);

		if (!files.Count())
		{
			EXPrint("[ExpansionMarketSettings] No existing market zone setting files at:" + EXPANSION_TRADER_ZONES_FOLDER + ". Creating defaults!");
			
			ExpansionStatic.MakeDirectoryRecursive(EXPANSION_TRADER_ZONES_FOLDER);
			DefaultTraderZones();
			return;
		}
		
		foreach (string fileName : files)
		{
			//! Strip '.json' extension
			fileName = fileName.Substring(0, fileName.Length() - 5);

			auto zone = ExpansionMarketTraderZone.Load(fileName);
			if (!zone)
				continue;

			zone.Update();
			m_TraderZones.Insert(zone);
		}
		
		//TraderPrint("LoadTraderZones - End");
	}

	// ------------------------------------------------------------
	protected void LoadTraders()
	{
		//TraderPrint("LoadTraders - Start");
		
		if (!MarketSystemEnabled)
			return;

		array< string > files = ExpansionStatic.FindFilesInLocation(EXPANSION_TRADER_FOLDER, ".json", true);

		if (!files.Count())
		{
			EXPrint("[ExpansionMarketSettings] No existing trader setting files at:" + EXPANSION_TRADER_FOLDER + ". Creating defaults!");

			ExpansionStatic.MakeDirectoryRecursive(EXPANSION_TRADER_FOLDER);

			DefaultTraders();

			return;
		}
		
		foreach (string fileName : files)
		{
			//! Strip '.json' extension
			fileName = fileName.Substring(0, fileName.Length() - 5);

			auto trader = ExpansionMarketTrader.Load(fileName);
			if (!trader)
				continue;

			m_Traders.Insert(trader);
		}
		
		//TraderPrint("LoadTraders - End");
	}	
	
	// ------------------------------------------------------------
	override bool OnRecieve(ParamsReadContext ctx)
	{
		//TraderPrint("OnRecieve - Start");
		
		ExpansionMarketSettings s = new ExpansionMarketSettings;

		ctx.Read(s.MarketSystemEnabled);
		ctx.Read(s.NetworkCategories);
		ctx.Read(s.CurrencyIcon);
		ctx.Read(s.ATMSystemEnabled);
		ctx.Read(s.MaxDepositMoney);
		ctx.Read(s.DefaultDepositMoney);
		ctx.Read(s.ATMPlayerTransferEnabled);
		ctx.Read(s.ATMPartyLockerEnabled);
		ctx.Read(s.MaxPartyDepositMoney);

		ctx.Read(s.UseWholeMapForATMPlayerList);
		ctx.Read(s.SellPricePercent);
		ctx.Read(s.NetworkBatchSize);
		ctx.Read(s.MaxVehicleDistanceToTrader);
		ctx.Read(s.MaxLargeVehicleDistanceToTrader);
		ctx.Read(s.LargeVehicles);
		ctx.Read(s.Currencies);

		#ifdef EXPANSIONMODVEHICLE
		ctx.Read(s.SZVehicleParkingTicketFine);
		#endif

		ctx.Read(DisableClientSellTransactionDetails);

		s.MarketMenuColors.OnReceive(ctx);

		CopyInternal(s);

		MarketMenuColors.Update();
		
		m_IsLoaded = true;
		
		ExpansionSettings.SI_Market.Invoke();
		
		//TraderPrint("OnRecieve - End");

		return true;
	}
	
	override void OnSend(ParamsWriteContext ctx)
	{
		ctx.Write(MarketSystemEnabled);
		ctx.Write(NetworkCategories);
		ctx.Write(CurrencyIcon);
		ctx.Write(ATMSystemEnabled);
		ctx.Write(MaxDepositMoney);
		ctx.Write(DefaultDepositMoney);
		ctx.Write(ATMPlayerTransferEnabled);
		ctx.Write(ATMPartyLockerEnabled);
		ctx.Write(MaxPartyDepositMoney);

		ctx.Write(UseWholeMapForATMPlayerList);
		ctx.Write(SellPricePercent);
		ctx.Write(NetworkBatchSize);
		ctx.Write(MaxVehicleDistanceToTrader);
		ctx.Write(MaxLargeVehicleDistanceToTrader);
		ctx.Write(LargeVehicles);
		ctx.Write(Currencies);

		#ifdef EXPANSIONMODVEHICLE
		ctx.Write(SZVehicleParkingTicketFine);
		#endif

		ctx.Write(DisableClientSellTransactionDetails);

		//! Do not send vehicle spawn positions (only used on server)

		MarketMenuColors.OnSend(ctx);
	}
	
	// ------------------------------------------------------------
	override int Send(PlayerIdentity identity)
	{
		//TraderPrint("Send - Start");
		
		if (!IsMissionHost())
		{
			return 0;
		}
		
		auto rpc = CreateRPC();
		OnSend(rpc);
		rpc.Expansion_Send(true, identity);
		
		//TraderPrint("Send - End and return");
		return 0;
	}

	// ------------------------------------------------------------
	override bool Copy(ExpansionSettingBase setting)
	{
		ExpansionMarketSettings s;
		if (!Class.CastTo(s, setting))
			return false;

		CopyInternal(s);
		return true;
	}
	
	// ------------------------------------------------------------
	private void CopyInternal( ExpansionMarketSettings s)
	{
#ifdef EXPANSIONTRACE
		auto trace = CF_Trace_1(ExpansionTracing.SETTINGS, this, "CopyInternal").Add(s);
#endif

		MarketSystemEnabled = s.MarketSystemEnabled;

		SellPricePercent = s.SellPricePercent;

		MarketMenuColors = s.MarketMenuColors;
		
		UseWholeMapForATMPlayerList = s.UseWholeMapForATMPlayerList;
		
		NetworkBatchSize = s.NetworkBatchSize;

		DisallowUnpersisted = s.DisallowUnpersisted;

		MaxVehicleDistanceToTrader = s.MaxVehicleDistanceToTrader;
		MaxLargeVehicleDistanceToTrader = s.MaxLargeVehicleDistanceToTrader;
		
		LargeVehicles.Copy(s.LargeVehicles);
		
		Currencies.Copy(s.Currencies);
		VehicleKeys.Copy(s.VehicleKeys);

		SZVehicleParkingTicketFine = s.SZVehicleParkingTicketFine;
		SZVehicleParkingFineUseKey = s.SZVehicleParkingFineUseKey;

		int i;
		ExpansionMarketSpawnPosition position;

		//! Need to clear spawn positions first
		LandSpawnPositions.Clear();
		for (i = 0; i < s.LandSpawnPositions.Count(); i++)
		{
			position = new ExpansionMarketSpawnPosition;
			position.Copy(s.LandSpawnPositions[i]);
			LandSpawnPositions.Insert(position);
		}
		
		//! Need to clear spawn positions first
		AirSpawnPositions.Clear();
		for (i = 0; i < s.AirSpawnPositions.Count(); i++)
		{
			position = new ExpansionMarketSpawnPosition;
			position.Copy(s.AirSpawnPositions[i]);
			AirSpawnPositions.Insert(position);
		}
		
		//! Need to clear spawn positions first
		WaterSpawnPositions.Clear();
		for (i = 0; i < s.WaterSpawnPositions.Count(); i++)
		{
			position = new ExpansionMarketSpawnPosition;
			position.Copy(s.WaterSpawnPositions[i]);
			WaterSpawnPositions.Insert(position);
		}

		if (!m_Categories.Count())
		{
			//! NEVER clear these here (dealt with by ClearMarketCaches which is called on mission finish), otherwise respawning will get rid of already synched categories and trader menu will be empty
			for (i = 0; i < s.NetworkCategories.Count(); i++)
			{
				ExpansionMarketCategory category = new ExpansionMarketCategory;
				category.Copy(s.NetworkCategories[i]);
				m_Categories.Insert(category.CategoryID, category);
			}
		}
		
		//! Need to clear spawn positions first
		#ifdef HypeTrain
		TrainSpawnPositions.Clear();
		for (i = 0; i < s.TrainSpawnPositions.Count(); i++)
		{
			position = new ExpansionMarketSpawnPosition;
			position.Copy(s.TrainSpawnPositions[i]);
			TrainSpawnPositions.Insert(position);
		}
		#endif

		ExpansionMarketSettingsBase sb = s;
		CopyInternal(sb);
	}
	
	private void CopyInternal( ExpansionMarketSettingsBase s)
	{
#ifdef EXPANSIONTRACE
		auto trace = CF_Trace_1(ExpansionTracing.SETTINGS, this, "CopyInternal").Add(s);
#endif

		CurrencyIcon = s.CurrencyIcon;
		
		ATMSystemEnabled = s.ATMSystemEnabled;
		MaxDepositMoney = s.MaxDepositMoney;
		DefaultDepositMoney = s.DefaultDepositMoney;
		ATMPlayerTransferEnabled = s.ATMPlayerTransferEnabled;
		ATMPartyLockerEnabled = s.ATMPartyLockerEnabled;
		MaxPartyDepositMoney = s.MaxPartyDepositMoney;
	}
	
	// ------------------------------------------------------------
	ExpansionMarketItem UpdateMarketItem_Client(ExpansionMarketNetworkItem networkItem)
	{
		//TraderPrint("UpdateMarketItem_Client - Start - " + networkItem.ClassName + " (" + networkItem.Stock + ") catID " + networkItem.CategoryID);

		string clsName = networkItem.ClassName;

		ExpansionMarketCategory category = GetCategory(networkItem.CategoryID);
		if (!category)
			return null;

		ExpansionMarketItem existingItem = category.GetItem(clsName, false);
		if ( existingItem )
		{
			//TraderPrint("UpdateMarketItem_Client - End and return existing item: " + existingItem);

			return existingItem;
		}

		ExpansionMarketItem item = category.AddItem(clsName, networkItem.MinPriceThreshold, networkItem.MaxPriceThreshold, networkItem.MinStockThreshold, networkItem.MaxStockThreshold, NULL, networkItem.Variants, networkItem.SellPricePercent, networkItem.QuantityPercent, networkItem.ItemID, networkItem.AttachmentIDs);

		//TraderPrint("UpdateMarketItem_Client - End and return newly added item: " + item);

		return item;
	}
	
	// ------------------------------------------------------------
	private void AddDefaultCategory(ExpansionMarketCategory category)
	{
		category.Defaults();

		//! Workaround: Assigning the result of ExpansionMarketCategory.Load to `category` directly in the `else` block nulls the reference >:(
		ExpansionMarketCategory loadedCat;

		//! 1.30 Experimental broke FindFile, make sure we don't overwrite existing files
		if (!FileExist(EXPANSION_MARKET_FOLDER + category.m_FileName + ".json"))
		{
			category.DefaultItems();
			category.Save();
			category.Finalize();
		}
		else
		{
			EXError.Info(this, "Not using defaults - loading existing market category " + category.m_FileName);
			loadedCat = ExpansionMarketCategory.Load(category.m_FileName);
			if (!loadedCat)
				return;

			category = loadedCat;
		}

		if (category.CategoryID == 0)
			CF.FormatError("Category %1 has an ID of 0! Not calling super in Defaults()?", category.m_FileName);

		ExpansionMarketCategory conflict = m_Categories[category.CategoryID];
		if (conflict)
		{
			CF.FormatError("Category %1 conflicts with %2 (same ID: %3)", category.m_FileName, conflict.m_FileName, category.CategoryID.ToString());
			return;
		}

		if (loadedCat)
			EXError.Info(this, "Adding category ID " + category.CategoryID + " (" + category.m_FileName + ")");

		m_Categories.Insert(category.CategoryID, category);
		NetworkCategories.Insert(new ExpansionMarketNetworkCategory(category));
	}

	override void Defaults()
	{
		m_Version = VERSION;
		
		MarketSystemEnabled = true;
		
		MaxVehicleDistanceToTrader = 120;
		MaxLargeVehicleDistanceToTrader = 744;
		LargeVehicles.Insert("expansionlhd");
		DefaultVehicleSpawnPositions();
		MarketMenuColors.Update();
		
		CurrencyIcon = "DayZExpansion/Core/GUI/icons/misc/coinstack2_64x64.edds";
		SellPricePercent = 75;
		NetworkBatchSize = 100;  //! Sync at most n items per batch
		
		ATMSystemEnabled = true;
		MaxDepositMoney = 100000;
		DefaultDepositMoney = 10000;
		ATMPlayerTransferEnabled = true;
		ATMPartyLockerEnabled = true;
		MaxPartyDepositMoney = 100000;
		UseWholeMapForATMPlayerList = false;
		
		DisallowUnpersisted = false;

		Currencies.Insert("expansionbanknotehryvnia");

		MaxSZVehicleParkingTime = 30 * 60;  //! 30 minutes
		SZVehicleParkingTicketFine = 0;
		SZVehicleParkingFineUseKey = true;

		VehicleKeys.Insert("ExpansionCarKey");
	}

	// ------------------------------------------------------------
	protected void DefaultCategories()
	{
		//TraderPrint("DefaultCategories - Start");
		if (MarketSystemEnabled || ATMSystemEnabled)
			AddDefaultCategory(new ExpansionMarketExchange);

		if (!MarketSystemEnabled)
			return;

		AddDefaultCategory(new ExpansionMarketAmmo);
		AddDefaultCategory(new ExpansionMarketAmmoBoxes);
		AddDefaultCategory(new ExpansionMarketArmbands);
		AddDefaultCategory(new ExpansionMarketAssaultRifles);
		AddDefaultCategory(new ExpansionMarketBackpacks);
		AddDefaultCategory(new ExpansionMarketBandanas);
		AddDefaultCategory(new ExpansionMarketBatteries);
		AddDefaultCategory(new ExpansionMarketBelts);
		AddDefaultCategory(new ExpansionMarketBlousesAndSuits);
	#ifdef EXPANSIONMODVEHICLE
		AddDefaultCategory(new ExpansionMarketBoats);
	#endif
		AddDefaultCategory(new ExpansionMarketBootsAndShoes);
		AddDefaultCategory(new ExpansionMarketButtstocks);
		AddDefaultCategory(new ExpansionMarketCaps);
		AddDefaultCategory(new ExpansionMarketCars);
		AddDefaultCategory(new ExpansionMarketCoatsAndJackets);
		AddDefaultCategory(new ExpansionMarketContainers);
		AddDefaultCategory(new ExpansionMarketDrinks);
		AddDefaultCategory(new ExpansionMarketElectronics);
		AddDefaultCategory(new ExpansionMarketSubmachineGuns);
		AddDefaultCategory(new ExpansionMarketExplosives);
		AddDefaultCategory(new ExpansionMarketEyewear);
		AddDefaultCategory(new ExpansionMarketFish);
		AddDefaultCategory(new ExpansionMarketFishing);
		AddDefaultCategory(new ExpansionMarketFood); 
		AddDefaultCategory(new ExpansionMarketGardening);
		AddDefaultCategory(new ExpansionMarketGhillies);
		AddDefaultCategory(new ExpansionMarketGloves);
		AddDefaultCategory(new ExpansionMarketHandguards);
		AddDefaultCategory(new ExpansionMarketHatsAndHoods);
		AddDefaultCategory(new ExpansionMarketHostersAndPouches);
	#ifdef EXPANSIONMODVEHICLE
		AddDefaultCategory(new ExpansionMarketHelicopters);
	#endif
		AddDefaultCategory(new ExpansionMarketHelmets);
		AddDefaultCategory(new ExpansionMarketKits);
		AddDefaultCategory(new ExpansionMarketKnifes);
	#ifdef EXPANSIONMODWEAPONS
		AddDefaultCategory(new ExpansionMarketLaunchers);
	#endif
		AddDefaultCategory(new ExpansionMarketLights);
		AddDefaultCategory(new ExpansionMarketLiquids);
		AddDefaultCategory(new ExpansionMarketLocks);
		AddDefaultCategory(new ExpansionMarketMagazines);
		AddDefaultCategory(new ExpansionMarketMasks);
		AddDefaultCategory(new ExpansionMarketMeat);
		AddDefaultCategory(new ExpansionMarketMedical);
		AddDefaultCategory(new ExpansionMarketMelee);
		AddDefaultCategory(new ExpansionMarketMuzzles);
		AddDefaultCategory(new ExpansionMarketNavigation);
		AddDefaultCategory(new ExpansionMarketOptics);
		AddDefaultCategory(new ExpansionMarketPants);
		AddDefaultCategory(new ExpansionMarketPistols);
		AddDefaultCategory(new ExpansionMarketRifles);
		AddDefaultCategory(new ExpansionMarketShirtsAndTShirts);
		AddDefaultCategory(new ExpansionMarketShotguns);
		AddDefaultCategory(new ExpansionMarketSkirtsAndDresses);
		AddDefaultCategory(new ExpansionMarketSniperRifles);
		AddDefaultCategory(new ExpansionMarketSupplies);
		AddDefaultCategory(new ExpansionMarketSweatersAndHoodies);
		AddDefaultCategory(new ExpansionMarketTents);
		AddDefaultCategory(new ExpansionMarketTools);
		AddDefaultCategory(new ExpansionMarketVegetables);
		AddDefaultCategory(new ExpansionMarketVehicleParts);
		AddDefaultCategory(new ExpansionMarketVests);
		AddDefaultCategory(new ExpansionMarketCrossbows);
		AddDefaultCategory(new ExpansionMarketEvent);
	#ifdef EXPANSIONMODVEHICLE
		AddDefaultCategory(new ExpansionMarketSpraycans);
	#endif
		AddDefaultCategory(new ExpansionMarketFlags);
		AddDefaultCategory(new ExpansionMarketBayonets);
		AddDefaultCategory(new ExpansionMarketFurnishings);

		ExpansionMarketCategory.AddDefaultAttachments();
		ExpansionMarketCategory.CreateStaticNetworkRepresentations();

		//TraderPrint("DefaultCategories - End");
	}
	
	// ------------------------------------------------------------
	protected void DefaultTraderZones()
	{		
		//TraderPrint("DefaultTraderZones - Start");
		
		switch (ExpansionStatic.GetCanonicalWorldName())
		{
			case "chernarusplus":
				m_TraderZones.Insert(new ExpansionMarketSvetloyarskZone);
				m_TraderZones.Insert(new ExpansionMarketKrasnostavZone);
				m_TraderZones.Insert(new ExpansionMarketKamenkaZone);
				m_TraderZones.Insert(new ExpansionMarketKamenkaBoatsZone);
				m_TraderZones.Insert(new ExpansionMarketBalotaAircraftsZone);
				m_TraderZones.Insert(new ExpansionMarketGreenMountainZone);
				break;
			case "namalsk":
				m_TraderZones.Insert(new ExpansionMarketJaloviskoZone);
				m_TraderZones.Insert(new ExpansionMarketNamalskAirstripZone);
				m_TraderZones.Insert(new ExpansionMarketTaraHarborZone);
				break;
			case "takistanplus":
				m_TraderZones.Insert(new ExpansionMarketMarastarZone);
				break;
			case "chiemsee":
				m_TraderZones.Insert(new ExpansionMarketKiesWerkZone);
				m_TraderZones.Insert(new ExpansionMarketNeviHoffZone);
				break;
			default:
				m_TraderZones.Insert(new ExpansionMarketTraderZone);
				break;
		}
		
		foreach (int i, ExpansionMarketTraderZone traderZone: m_TraderZones)
		{
			traderZone.Defaults();

			//! 1.30 Experimental broke FindFile, make sure we don't overwrite existing files
			if (!FileExist(EXPANSION_TRADER_ZONES_FOLDER + traderZone.m_FileName + ".json"))
			{
				traderZone.Update();
				traderZone.Save();
			}
			else
			{
				EXError.Info(this, "Not using defaults - loading existing market trader zone " + traderZone.m_FileName);
				traderZone = ExpansionMarketTraderZone.Load(traderZone.m_FileName);
				if (traderZone)
					m_TraderZones[i] = traderZone;
			}
		}
		
		//TraderPrint("DefaultTraderZones - End");
	}

	// ------------------------------------------------------------
	protected void DefaultTraders()
	{
		//TraderPrint("DefaultTraders - Start");
	
	#ifdef EXPANSIONMODVEHICLE
		m_Traders.Insert(new ExpansionMarketTraderAircraft);
		m_Traders.Insert(new ExpansionMarketTraderBoats);
	#endif
		m_Traders.Insert(new ExpansionMarketTraderAttachments);
		m_Traders.Insert(new ExpansionMarketTraderBuildingSupplies);
		m_Traders.Insert(new ExpansionMarketTraderClothing);
		m_Traders.Insert(new ExpansionMarketTraderClothingAccessories);
		m_Traders.Insert(new ExpansionMarketTraderComponents);
		m_Traders.Insert(new ExpansionMarketTraderConsumables);
		m_Traders.Insert(new ExpansionMarketTraderEvent);
		m_Traders.Insert(new ExpansionMarketTraderExchange);
		m_Traders.Insert(new ExpansionMarketTraderFishing);
		m_Traders.Insert(new ExpansionMarketTraderMedicals);
		m_Traders.Insert(new ExpansionMarketTraderSpecial);
		m_Traders.Insert(new ExpansionMarketTraderSpraycans);
		m_Traders.Insert(new ExpansionMarketTraderVehicleParts);
		m_Traders.Insert(new ExpansionMarketTraderVehicles);
		m_Traders.Insert(new ExpansionMarketTraderWeapons);
		
		foreach (int i, ExpansionMarketTrader trader: m_Traders)
		{
			trader.Defaults();

			//! 1.30 Experimental broke FindFile, make sure we don't overwrite existing files
			if (!FileExist(EXPANSION_TRADER_FOLDER + trader.m_FileName + ".json"))
			{
				trader.DefaultCurrencies();
				trader.DefaultItems();
				trader.Save();
				trader.Finalize();
			}
			else
			{
				EXError.Info(this, "Not using defaults - loading existing market trader " + trader.m_FileName);
				trader = ExpansionMarketTrader.Load(trader.m_FileName);
				if (trader)
					m_Traders[i] = trader;
			}
		}
		
		//TraderPrint("DefaultTraders - End");
	}
	
	// ------------------------------------------------------------
	protected void DefaultVehicleSpawnPositions()
	{
		//TraderPrint("DefaultVehicleSpawnAreas - Start");

		if (!MarketSystemEnabled)
			return;

		switch (ExpansionStatic.GetCanonicalWorldName())
		{
			case "chernarusplus":
				DefaultChernarusSpawnPositions();
				break;
			case "namalsk":
				DefaultNamalskSpawnPositions();
				break;
			case "takistanplus":
				DefaultTakistanSpawnPositions();
				break;
			case "chiemsee":
				DefaultChiemseeSpawnPositions();
				break;
		}

		//TraderPrint("DefaultVehicleSpawnAreas - End");
	}
	
	// ------------------------------------------------------------
	void DefaultChernarusSpawnPositions()
	{
		ExpansionMarketSpawnPosition position;
		
		//! Cars - Vehicle Trader - Krasno
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(11903.4, 140.0, 12455.1);
		position.Orientation = Vector(24.0, 0.0, 0.0); 
		LandSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(11898.4, 140.0, 12481.6);
		position.Orientation = Vector(24.0, 0.0, 0.0); 
		LandSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(11878.0, 140.0, 12482.8);
		position.Orientation = Vector(24.0, 0.0, 0.0); 
		LandSpawnPositions.Insert(position);
		
		//! Cars - Vehicle Trader - Kamenka
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(1145.0, 6.0, 2405.0);
		position.Orientation = Vector(0.0, 0.0, 0.0);
		LandSpawnPositions.Insert(position);
		
		// Cars - Vehicle Trader - Green Mountain Trader
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(3722.77, 402.0, 6018.93);
		position.Orientation = Vector(138.0, 0.0, 0.0);
		LandSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(3737.19, 402.7, 6001.95);
		position.Orientation = Vector(138.0, 0.0, 0.0);
		LandSpawnPositions.Insert(position);
		
		//! Aircraft - Aircraft Trader - Krasno
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(12178.9, 140.0, 12638.4);
		position.Orientation = Vector(-157.2, 0.0, 0.0); 
		AirSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(12126.7, 140.0, 12664.7);
		position.Orientation = Vector(-66.6, 0.0, 0.0); 
		AirSpawnPositions.Insert(position);
		
		//! Aircraft - Aircraft Trader - Balota
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(5006.27, 9.5, 2491.1);
		position.Orientation = Vector(-131.7, 0.0, 0.0); 
		AirSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(4982.0, 9.5, 2468.0);
		position.Orientation = Vector(-131.7, 0.0, 0.0);
		AirSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(4968.0, 9.5, 2513.0);
		position.Orientation = Vector(-131.7, 0.0, 0.0);
		AirSpawnPositions.Insert(position);
		
		//! Water - Boats Trader - Kamenka
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(1759.0, 0.0, 1994.0);
		position.Orientation = Vector(0.0, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
		
		//! Water - Boats Trader - Sventlo
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(14347.8, 0.0, 13235.8);
		position.Orientation = Vector(-147.5, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(14344.1, 0.0, 13219.7);
		position.Orientation = Vector(-147.5, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(14360.9, 0.0, 13246.7);
		position.Orientation = Vector(-147.5, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
	
		//! Water - LHD - Boats Trader - Kamenka
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(1760.0, 0.0, 1730.0);
		position.Orientation = Vector(0.0, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
		
		//! Water - LHD - Boats Trader - Sventlo
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(14540.0, 0.0, 12995.0);
		position.Orientation = Vector(0.0, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
	}
	
	// ------------------------------------------------------------
	void DefaultNamalskSpawnPositions()
	{
		ExpansionMarketSpawnPosition position;
		
		//! Aircraft - Aircraft Trader - Airfield
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(6316.43, 21.0, 9491.48);
		position.Orientation = Vector(0.0, 0.0, 0.0); 
		AirSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(6316.49, 21.0, 9463.48);
		position.Orientation = Vector(0.0, 0.0, 0.0); 
		AirSpawnPositions.Insert(position);
		
		//! Cars - Jalovisko Trader CameraType
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(8585, 15.3904, 10482.7);
		position.Orientation = Vector(-63.0, 0.0, 0.0); 
		LandSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(8561.96, 15.4844, 10495);
		position.Orientation = Vector(-63.0, 0.0, 0.0); 
		LandSpawnPositions.Insert(position);
		
		//! Water - Boats Trader - Tara Harbor
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(8055.79, 0.7295, 7582.59);
		position.Orientation = Vector(33.2414, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
		
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(8059, 0.233, 7597.12);
		position.Orientation = Vector(33.2414, 0.0, 0.0); 
		WaterSpawnPositions.Insert(position);
	}
	
	// ------------------------------------------------------------
	void DefaultTakistanSpawnPositions()
	{
		ExpansionMarketSpawnPosition position;
		
		//! Cars - Vehicle Trader - Marastar
		position = new ExpansionMarketSpawnPosition;
		position.Position = Vector(4603.24, 4.2, 12332.2);
		position.Orientation = Vector(203.0, 0.0, 0.0); 
		LandSpawnPositions.Insert(position);
	}
	
	// ------------------------------------------------------------
	void DefaultChiemseeSpawnPositions()
	{
		//! TODO: Make Air, Boat and Ground spawn pos !
	}
	
	// ------------------------------------------------------------
	override bool IsLoaded()
	{
		return m_IsLoaded;
	}

	// ------------------------------------------------------------
	override void Unload()
	{
		m_IsLoaded = false;
	}
	
	// ------------------------------------------------------------
	override bool OnLoad()
	{
		//TraderPrint("Load - Start");

		m_IsLoaded = true;
			
		//! Move existing settings file over from old location in $profile to new location in $mission
		string fileNameOld = EXPANSION_SETTINGS_FOLDER + "MarketSettings.json";
		if (FileExist(fileNameOld))
			MoveSettings(fileNameOld, EXPANSION_MARKET_SETTINGS);

		bool marketSettingsExist = FileExist(EXPANSION_MARKET_SETTINGS);

		//! Settings have to be loaded BEFORE categories, else NetworkCategories will not be updated correctly!
		if (marketSettingsExist)
		{
			EXPrint("[ExpansionMarketSettings] Load existing setting file:" + EXPANSION_MARKET_SETTINGS);
			
			ExpansionMarketSettings settingsDefault = new ExpansionMarketSettings;
			settingsDefault.Defaults();

			ExpansionMarketSettingsBase settingsBase;
			ExpansionJsonFileParser<ExpansionMarketSettingsBase>.Load(EXPANSION_MARKET_SETTINGS, settingsBase);

			bool save;

			if (settingsBase.m_Version < VERSION)
			{
				EXPrint("[ExpansionMarketTrader] Load - Converting v" + settingsBase.m_Version + " \"" + EXPANSION_MARKET_SETTINGS + "\" to v" + VERSION);

				if (settingsBase.m_Version < 4)
					CopyInternal(settingsBase);

				if (settingsBase.m_Version < 2)
				{
					ExpansionMarketSettingsV1 settings_v1;

					ExpansionJsonFileParser<ExpansionMarketSettingsV1>.Load(EXPANSION_MARKET_SETTINGS, settings_v1);

					//! ExpansionMarketSpawnPosition was added with version 2
					foreach (vector landSpawnPos : settings_v1.LandSpawnPositions)
					{
						LandSpawnPositions.Insert(new ExpansionMarketSpawnPosition(landSpawnPos));
					}
					foreach (vector airSpawnPos : settings_v1.AirSpawnPositions)
					{
						AirSpawnPositions.Insert(new ExpansionMarketSpawnPosition(airSpawnPos));
					}
					foreach (vector waterSpawnPos : settings_v1.WaterSpawnPositions)
					{
						WaterSpawnPositions.Insert(new ExpansionMarketSpawnPosition(waterSpawnPos));
					}

					SellPricePercent = settingsDefault.SellPricePercent;  //! SellPricePercent was added with version 2
				}

				if (settingsBase.m_Version < 3)
				{
					ExpansionMarketSettingsV2 settings_v2;

					ExpansionJsonFileParser<ExpansionMarketSettingsV2>.Load(EXPANSION_MARKET_SETTINGS, settings_v2);

					MarketMenuColors.Set("BaseColorVignette", settings_v2.MarketMenuColors.BaseColorVignette);
					MarketMenuColors.Set("BaseColorHeaders", settings_v2.MarketMenuColors.BaseColorHeaders);
					MarketMenuColors.Set("BaseColorLabels", settings_v2.MarketMenuColors.BaseColorLabels);
					MarketMenuColors.Set("BaseColorText", settings_v2.MarketMenuColors.BaseColorTexts);
					MarketMenuColors.Set("BaseColorCheckboxes", settings_v2.MarketMenuColors.BaseColorCheckboxes);
					MarketMenuColors.Set("BaseColorInfoSectionBackground", settings_v2.MarketMenuColors.BaseColorInfoSectionBackground);
					MarketMenuColors.Set("BaseColorTooltipsBackground", settings_v2.MarketMenuColors.BaseColorTooltipsBackground);
					MarketMenuColors.Set("ColorDecreaseQuantityButton", settings_v2.MarketMenuColors.ColorDecreaseQuantityButton);
					MarketMenuColors.Set("ColorDecreaseQuantityIcon", settings_v2.MarketMenuColors.ColorDecreaseQuantityIcon);
					MarketMenuColors.Set("ColorSetQuantityButton", settings_v2.MarketMenuColors.ColorSetQuantityButton);
					MarketMenuColors.Set("ColorIncreaseQuantityButton", settings_v2.MarketMenuColors.ColorIncreaseQuantityButton);
					MarketMenuColors.Set("ColorIncreaseQuantityIcon", settings_v2.MarketMenuColors.ColorIncreaseQuantityIcon);
					MarketMenuColors.Set("ColorSellPanel", settings_v2.MarketMenuColors.ColorSellPanel);
					MarketMenuColors.Set("ColorSellButton", settings_v2.MarketMenuColors.ColorSellButton);
					MarketMenuColors.Set("ColorBuyPanel", settings_v2.MarketMenuColors.ColorBuyPanel);
					MarketMenuColors.Set("ColorBuyButton", settings_v2.MarketMenuColors.ColorBuyButton);
					MarketMenuColors.Set("ColorMarketIcon", settings_v2.MarketMenuColors.ColorMarketIcon);
					MarketMenuColors.Set("ColorFilterOptionsButton", settings_v2.MarketMenuColors.ColorFilterOptionsButton);
					MarketMenuColors.Set("ColorFilterOptionsIcon", settings_v2.MarketMenuColors.ColorFilterOptionsIcon);
					MarketMenuColors.Set("ColorSearchFilterButton", settings_v2.MarketMenuColors.ColorSearchFilterButton);
					MarketMenuColors.Set("ColorCategoryButton", settings_v2.MarketMenuColors.ColorCategoryButton);
					MarketMenuColors.Set("ColorCategoryCollapseIcon", settings_v2.MarketMenuColors.ColorCategoryCollapseIcon);
					MarketMenuColors.Set("ColorCurrencyDenominationText", settings_v2.MarketMenuColors.ColorCurrencyDenominationTexts);
					MarketMenuColors.Set("ColorItemButton", settings_v2.MarketMenuColors.ColorItemButton);
					MarketMenuColors.Set("ColorItemInfoIcon", settings_v2.MarketMenuColors.ColorItemInfoIcon);
					MarketMenuColors.Set("ColorItemInfoTitle", settings_v2.MarketMenuColors.ColorItemInfoTitle);
					MarketMenuColors.Set("ColorItemInfoHasContainerItems", settings_v2.MarketMenuColors.ColorItemInfoHasContainerItems);
					MarketMenuColors.Set("ColorItemInfoHasAttachments", settings_v2.MarketMenuColors.ColorItemInfoHasAttachments);
					MarketMenuColors.Set("ColorItemInfoHasBullets", settings_v2.MarketMenuColors.ColorItemInfoHasBullets);
					MarketMenuColors.Set("ColorItemInfoIsAttachment", settings_v2.MarketMenuColors.ColorItemInfoIsAttachment);
					MarketMenuColors.Set("ColorItemInfoIsEquipped", settings_v2.MarketMenuColors.ColorItemInfoIsEquiped);
					MarketMenuColors.Set("ColorItemInfoAttachments", settings_v2.MarketMenuColors.ColorItemInfoAttachments);
					MarketMenuColors.Set("ColorToggleCategoriesText", settings_v2.MarketMenuColors.ColorToggleCategoriesText);
					MarketMenuColors.Set("ColorCategoryCorners", settings_v2.MarketMenuColors.ColorCategoryCorners);
					MarketMenuColors.Set("ColorCategoryBackground", settings_v2.MarketMenuColors.ColorCategoryBackground);
					
					UseWholeMapForATMPlayerList = settingsDefault.UseWholeMapForATMPlayerList;  //! UseWholeMapForATMPlayerList was added with version 3
				}

				if (settingsBase.m_Version < 4)
				{
					ExpansionMarketSettingsV3 settings_v3;

					ExpansionJsonFileParser<ExpansionMarketSettingsV3>.Load(EXPANSION_MARKET_SETTINGS, settings_v3);

					SellPricePercent = settings_v3.SellPricePercent;
					MarketMenuColors = settings_v3.MarketMenuColors;
					UseWholeMapForATMPlayerList = settings_v3.UseWholeMapForATMPlayerList;

					//! Convert V3 spawn positions to V4
					ExpansionMarketSpawnPosition pos;
					foreach (ExpansionMarketSpawnPositionV1 asp_v1: settings_v3.AirSpawnPositions)
					{
						pos = new ExpansionMarketSpawnPosition(asp_v1.Position, asp_v1.Direction);
						AirSpawnPositions.Insert(pos);
					}
					foreach (ExpansionMarketSpawnPositionV1 lsp_v1: settings_v3.LandSpawnPositions)
					{
						pos = new ExpansionMarketSpawnPosition(lsp_v1.Position, lsp_v1.Direction);
						LandSpawnPositions.Insert(pos);
					}
					foreach (ExpansionMarketSpawnPositionV1 wsp_v1: settings_v3.WaterSpawnPositions)
					{
						pos = new ExpansionMarketSpawnPosition(wsp_v1.Position, wsp_v1.Direction);
						WaterSpawnPositions.Insert(pos);
					}
				}
				else
				{
					ExpansionJsonFileParser<ExpansionMarketSettings>.Load(EXPANSION_MARKET_SETTINGS, this);
				}

				if (settingsBase.m_Version < 5)
				{
					NetworkBatchSize = settingsDefault.NetworkBatchSize;
				}

				if (settingsBase.m_Version < 6)
				{
					MaxVehicleDistanceToTrader = settingsDefault.MaxVehicleDistanceToTrader;
					MaxLargeVehicleDistanceToTrader = settingsDefault.MaxLargeVehicleDistanceToTrader;
					LargeVehicles.Copy(settingsDefault.LargeVehicles);
				}

				if (settingsBase.m_Version < 7)
				{
					MarketMenuColors.BaseColorTooltipsHeaders = settingsDefault.MarketMenuColors.BaseColorTooltipsHeaders;
				}
				
				if (settingsBase.m_Version < 9)
				{
					Currencies.Copy(settingsDefault.Currencies);
				}
				
				if (settingsBase.m_Version < 10)
				{
					VehicleKeys.Copy(settingsDefault.VehicleKeys);
				}
				
				if (settingsBase.m_Version < 11)
				{
					if (CurrencyIcon == "DayZExpansion/Market/GUI/icons/coinstack2_64x64.edds")
						CurrencyIcon = "DayZExpansion/Core/GUI/icons/misc/coinstack2_64x64.edds";
				}
				
				if (settingsBase.m_Version < 12 && !MaxSZVehicleParkingTime)
				{
					MaxSZVehicleParkingTime = settingsDefault.MaxSZVehicleParkingTime;
				}
				if (settingsBase.m_Version < 14)
				{
					SZVehicleParkingFineUseKey = settingsDefault.SZVehicleParkingFineUseKey;
				}

				if (settingsBase.m_Version < 15)
				{
					DisallowUnpersisted = settingsDefault.DisallowUnpersisted;
				}

				m_Version = VERSION;
				save = true;
			}
			else
			{
				ExpansionJsonFileParser<ExpansionMarketSettings>.Load(EXPANSION_MARKET_SETTINGS, this);
			}

			MarketMenuColors.Update();

			if (NetworkCategories.Count() > 0)
			{
				//! Never use saved network categories
				NetworkCategories.Clear();
				//! Save without categories
				save = true;
			}

			//! Special case: Need to save before loading categories
			if (save)
				Save();

			LargeVehicles = StringArrayToLower(LargeVehicles);

			Currencies = StringArrayToLower(Currencies);
		}
		else
		{
			EXPrint("[ExpansionMarketSettings] No existing setting files:" + EXPANSION_MARKET_SETTINGS + ". Creating defaults!");
			Defaults();
		}

		LoadCategories();
		LoadTraders();
		LoadTraderZones();

		if (!marketSettingsExist)
		{
			Save();
		}
		
		//TraderPrint("Load - End");
		
		//! NOTE: Special case, we always return true
		return true;
	}

	// ------------------------------------------------------------
	override bool OnSave()
	{		
		Print("[ExpansionMarketSettings] Saving settings");
		
		//! Never save network categories
		array<ref ExpansionMarketNetworkCategory> cats = NetworkCategories;
		NetworkCategories = NULL;

		ExpansionJsonFileParser<ExpansionMarketSettings>.Save(EXPANSION_MARKET_SETTINGS, this);

		NetworkCategories = cats;

		return true;
	}

	// ------------------------------------------------------------
	ExpansionMarketItem GetItem(string clsName, bool checkCategoryFinalized = true)
	{
		Expansion_Error("DEPRECATED, please use ExpansionMarketCategory::GetGlobalItem", m_GetItemDeprecationCheck);

		ExpansionMarketItem item = ExpansionMarketCategory.GetGlobalItem(clsName, checkCategoryFinalized);

		return item;
	}

	ExpansionMarketItem GetItem(int itemID, bool checkCategoryFinalized = true)
	{
		Expansion_Error("DEPRECATED, please use ExpansionMarketCategory::GetGlobalItem", m_GetItemDeprecationCheck);

		ExpansionMarketItem item = ExpansionMarketCategory.GetGlobalItem(itemID, checkCategoryFinalized);

		return item;
	}

	// ------------------------------------------------------------
	// Expansion ExpansionMarketCategory GetCategory
	// ------------------------------------------------------------
	map<int, ref ExpansionMarketCategory> GetCategories()
	{
		return m_Categories;
	}

	// ------------------------------------------------------------
	ExpansionMarketCategory GetCategory(int id)
	{
		return m_Categories.Get(id);
	}

	//! Server only
	ExpansionMarketCategory GetCategory(string fileName)
	{
		foreach (int categoryID, ExpansionMarketCategory currentCategory : m_Categories)
		{
			if (CF_String.EqualsIgnoreCase(currentCategory.m_FileName, fileName))
				return currentCategory;
		}

		return NULL;
	}

	// ------------------------------------------------------------
	ExpansionMarketTraderZone GetTraderZoneByPosition(vector position)
	{
		//TraderPrint("GetTraderZoneByPosition - Start");
		
		float closestDistance = -1;
		ExpansionMarketTraderZone closestZone;
		if (m_TraderZones.Count() != 0)
		{
			foreach (ExpansionMarketTraderZone currentZone : m_TraderZones)
			{
				float distance = vector.Distance(currentZone.Position, position);
				if (distance > currentZone.Radius)
					continue;
				if (closestDistance < 0 || distance <= closestDistance)
				{
					closestDistance = distance;
					closestZone = currentZone;
				}
			}
		}

		//TraderPrint("GetTraderZoneByPosition - End - Null");
		return closestZone;
	}

	float GetMinVehicleDistanceToTrader(string className)
	{
		className.ToLower();
		if (MaxVehicleDistanceToTrader < MaxLargeVehicleDistanceToTrader)
		{
			foreach (string largeVehicle : LargeVehicles)
			{
				if (className == largeVehicle)
					return MaxVehicleDistanceToTrader;  //! Use normal vehicle max distance as large vehicle min distance
			}
		}
		return 0;
	}

	float GetMaxVehicleDistanceToTrader(string className)
	{
		className.ToLower();
		foreach (string largeVehicle : LargeVehicles)
		{
			if (className == largeVehicle)
				return MaxLargeVehicleDistanceToTrader;
		}
		return MaxVehicleDistanceToTrader;
	}

	// ------------------------------------------------------------
	ExpansionMarketTrader GetMarketTrader(string fileName)
	{
		foreach (ExpansionMarketTrader currentTrader : m_Traders)
		{
			if (CF_String.EqualsIgnoreCase(currentTrader.m_FileName, fileName))
			{
				return currentTrader;
			}
		}
		return NULL;
	}
	
	void AddMarketTrader(ExpansionMarketTrader trader)
	{
		EXPrint("Caching trader " + trader.m_FileName);
		m_Traders.Insert(trader);
	}

	void ClearMarketCaches()
	{
		EXPrint("Clearing cached categories " + m_Categories.Count());
		m_Categories.Clear();
		ExpansionMarketCategory.ClearGlobalItems();
		EXPrint("Clearing cached traders " + m_Traders.Count());
		m_Traders.Clear();
	}
	
	void AddMarketZone(ExpansionMarketTraderZone zone)
	{
		m_TraderZones.Insert(zone);
	}

	// ------------------------------------------------------------
	string GetAmmoBoxWithAmmoName(string name)
	{
		EXError.WarnOnce(this, "ExpansionMarketSettings::GetAmmoBoxWithAmmoName is DEPRECATED, use DayZGame::Expansion_GetAmmoBoxByAmmoName");
		return GetDayZGame().Expansion_GetAmmoBoxByAmmoName(name);
	}

	// ------------------------------------------------------------
	void TraderPrint(string text)
	{
		Print("ExpansionMarketSettings::" + text );
	}
	
	// ------------------------------------------------------------	
	override string SettingName()
	{
		return "Market Settings";
	}

	static TStringArray StringArrayToLower(TStringArray input)
	{
		TStringArray output();
		foreach (string entry : input)
		{
			entry.ToLower();
			output.Insert(entry);
		}
		return output;
	}
}