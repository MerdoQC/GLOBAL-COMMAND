#include "GCivilStrategy.h"

const TArray<FGCivilCountry>& FGCivilStrategy::Countries()
{
    static const TArray<FGCivilCountry> Rows = {
        {TEXT("DZ"), TEXT("Cezayir"), TEXT("Cezayir"), TEXT("Afrika")},
        {TEXT("AO"), TEXT("Angola"), TEXT("Luanda"), TEXT("Afrika")},
        {TEXT("BJ"), TEXT("Benin"), TEXT("Porto-Novo"), TEXT("Afrika")},
        {TEXT("BW"), TEXT("Botsvana"), TEXT("Gaborone"), TEXT("Afrika")},
        {TEXT("BF"), TEXT("Burkina Faso"), TEXT("Ouagadougou"), TEXT("Afrika")},
        {TEXT("BI"), TEXT("Burundi"), TEXT("Gitega"), TEXT("Afrika")},
        {TEXT("CV"), TEXT("Cabo Verde"), TEXT("Praia"), TEXT("Afrika")},
        {TEXT("CM"), TEXT("Kamerun"), TEXT("Yaoundé"), TEXT("Afrika")},
        {TEXT("CF"), TEXT("Orta Afrika Cumhuriyeti"), TEXT("Bangui"), TEXT("Afrika")},
        {TEXT("TD"), TEXT("Çad"), TEXT("Encemine"), TEXT("Afrika")},
        {TEXT("KM"), TEXT("Komorlar"), TEXT("Moroni"), TEXT("Afrika")},
        {TEXT("CG"), TEXT("Kongo Cumhuriyeti"), TEXT("Brazzaville"), TEXT("Afrika")},
        {TEXT("CD"), TEXT("Kongo Demokratik Cumhuriyeti"), TEXT("Kinşasa"), TEXT("Afrika")},
        {TEXT("CI"), TEXT("Fildişi Sahili"), TEXT("Yamoussoukro"), TEXT("Afrika")},
        {TEXT("DJ"), TEXT("Cibuti"), TEXT("Cibuti"), TEXT("Afrika")},
        {TEXT("EG"), TEXT("Mısır"), TEXT("Kahire"), TEXT("Afrika / Asya")},
        {TEXT("GQ"), TEXT("Ekvator Ginesi"), TEXT("—"), TEXT("Afrika")},
        {TEXT("ER"), TEXT("Eritre"), TEXT("Asmara"), TEXT("Afrika")},
        {TEXT("SZ"), TEXT("Esvatini"), TEXT("Mbabane / Lobamba"), TEXT("Afrika")},
        {TEXT("ET"), TEXT("Etiyopya"), TEXT("Addis Ababa"), TEXT("Afrika")},
        {TEXT("GA"), TEXT("Gabon"), TEXT("Libreville"), TEXT("Afrika")},
        {TEXT("GM"), TEXT("Gambiya"), TEXT("Banjul"), TEXT("Afrika")},
        {TEXT("GH"), TEXT("Gana"), TEXT("Akra"), TEXT("Afrika")},
        {TEXT("GN"), TEXT("Gine"), TEXT("Konakri"), TEXT("Afrika")},
        {TEXT("GW"), TEXT("Gine-Bissau"), TEXT("Bissau"), TEXT("Afrika")},
        {TEXT("KE"), TEXT("Kenya"), TEXT("Nairobi"), TEXT("Afrika")},
        {TEXT("LS"), TEXT("Lesotho"), TEXT("Maseru"), TEXT("Afrika")},
        {TEXT("LR"), TEXT("Liberya"), TEXT("Monrovia"), TEXT("Afrika")},
        {TEXT("LY"), TEXT("Libya"), TEXT("Trablus"), TEXT("Afrika")},
        {TEXT("MG"), TEXT("Madagaskar"), TEXT("Antananarivo"), TEXT("Afrika")},
        {TEXT("MW"), TEXT("Malavi"), TEXT("Lilongwe"), TEXT("Afrika")},
        {TEXT("ML"), TEXT("Mali"), TEXT("Bamako"), TEXT("Afrika")},
        {TEXT("MR"), TEXT("Moritanya"), TEXT("Nuakşot"), TEXT("Afrika")},
        {TEXT("MU"), TEXT("Mauritius"), TEXT("Port Louis"), TEXT("Afrika")},
        {TEXT("MA"), TEXT("Fas"), TEXT("Rabat"), TEXT("Afrika")},
        {TEXT("MZ"), TEXT("Mozambik"), TEXT("Maputo"), TEXT("Afrika")},
        {TEXT("NA"), TEXT("Namibya"), TEXT("Windhoek"), TEXT("Afrika")},
        {TEXT("NE"), TEXT("Nijer"), TEXT("Niamey"), TEXT("Afrika")},
        {TEXT("NG"), TEXT("Nijerya"), TEXT("Abuja"), TEXT("Afrika")},
        {TEXT("RW"), TEXT("Ruanda"), TEXT("Kigali"), TEXT("Afrika")},
        {TEXT("ST"), TEXT("São Tomé ve Príncipe"), TEXT("São Tomé"), TEXT("Afrika")},
        {TEXT("SN"), TEXT("Senegal"), TEXT("Dakar"), TEXT("Afrika")},
        {TEXT("SC"), TEXT("Seyşeller"), TEXT("Victoria"), TEXT("Afrika")},
        {TEXT("SL"), TEXT("Sierra Leone"), TEXT("Freetown"), TEXT("Afrika")},
        {TEXT("SO"), TEXT("Somali"), TEXT("Mogadişu"), TEXT("Afrika")},
        {TEXT("ZA"), TEXT("Güney Afrika"), TEXT("Pretoria / Cape Town / Bloemfontein"), TEXT("Afrika")},
        {TEXT("SS"), TEXT("Güney Sudan"), TEXT("Juba"), TEXT("Afrika")},
        {TEXT("SD"), TEXT("Sudan"), TEXT("Hartum"), TEXT("Afrika")},
        {TEXT("TZ"), TEXT("Tanzanya"), TEXT("Dodoma"), TEXT("Afrika")},
        {TEXT("TG"), TEXT("Togo"), TEXT("Lomé"), TEXT("Afrika")},
        {TEXT("TN"), TEXT("Tunus"), TEXT("Tunus"), TEXT("Afrika")},
        {TEXT("UG"), TEXT("Uganda"), TEXT("Kampala"), TEXT("Afrika")},
        {TEXT("ZM"), TEXT("Zambiya"), TEXT("Lusaka"), TEXT("Afrika")},
        {TEXT("ZW"), TEXT("Zimbabve"), TEXT("Harare"), TEXT("Afrika")},
        {TEXT("AF"), TEXT("Afganistan"), TEXT("Kabil"), TEXT("Asya")},
        {TEXT("AM"), TEXT("Ermenistan"), TEXT("Erivan"), TEXT("Asya")},
        {TEXT("AZ"), TEXT("Azerbaycan"), TEXT("Bakü"), TEXT("Asya / Avrupa")},
        {TEXT("BH"), TEXT("Bahreyn"), TEXT("Manama"), TEXT("Asya")},
        {TEXT("BD"), TEXT("Bangladeş"), TEXT("Dakka"), TEXT("Asya")},
        {TEXT("BT"), TEXT("Butan"), TEXT("Thimphu"), TEXT("Asya")},
        {TEXT("BN"), TEXT("Brunei"), TEXT("Bandar Seri Begawan"), TEXT("Asya")},
        {TEXT("KH"), TEXT("Kamboçya"), TEXT("Phnom Penh"), TEXT("Asya")},
        {TEXT("CN"), TEXT("Çin"), TEXT("Pekin"), TEXT("Asya")},
        {TEXT("CY"), TEXT("Kıbrıs Cumhuriyeti"), TEXT("Lefkoşa"), TEXT("Asya")},
        {TEXT("GE"), TEXT("Gürcistan"), TEXT("Tiflis"), TEXT("Asya / Avrupa")},
        {TEXT("IN"), TEXT("Hindistan"), TEXT("Yeni Delhi"), TEXT("Asya")},
        {TEXT("ID"), TEXT("Endonezya"), TEXT("—"), TEXT("Asya")},
        {TEXT("IR"), TEXT("İran"), TEXT("Tahran"), TEXT("Asya")},
        {TEXT("IQ"), TEXT("Irak"), TEXT("Bağdat"), TEXT("Asya")},
        {TEXT("IL"), TEXT("İsrail"), TEXT("Kudüs (statüsü ihtilaflı)"), TEXT("Asya")},
        {TEXT("JP"), TEXT("Japonya"), TEXT("Tokyo"), TEXT("Asya")},
        {TEXT("JO"), TEXT("Ürdün"), TEXT("Amman"), TEXT("Asya")},
        {TEXT("KZ"), TEXT("Kazakistan"), TEXT("Astana"), TEXT("Asya / Avrupa")},
        {TEXT("KW"), TEXT("Kuveyt"), TEXT("Kuveyt"), TEXT("Asya")},
        {TEXT("KG"), TEXT("Kırgızistan"), TEXT("Bişkek"), TEXT("Asya")},
        {TEXT("LA"), TEXT("Laos"), TEXT("Vientiane"), TEXT("Asya")},
        {TEXT("LB"), TEXT("Lübnan"), TEXT("Beyrut"), TEXT("Asya")},
        {TEXT("MY"), TEXT("Malezya"), TEXT("Kuala Lumpur"), TEXT("Asya")},
        {TEXT("MV"), TEXT("Maldivler"), TEXT("Malé"), TEXT("Asya")},
        {TEXT("MN"), TEXT("Moğolistan"), TEXT("Ulan Batur"), TEXT("Asya")},
        {TEXT("MM"), TEXT("Myanmar"), TEXT("Naypyidaw"), TEXT("Asya")},
        {TEXT("NP"), TEXT("Nepal"), TEXT("Katmandu"), TEXT("Asya")},
        {TEXT("KP"), TEXT("Kuzey Kore"), TEXT("Pyongyang"), TEXT("Asya")},
        {TEXT("OM"), TEXT("Umman"), TEXT("Maskat"), TEXT("Asya")},
        {TEXT("PK"), TEXT("Pakistan"), TEXT("İslamabad"), TEXT("Asya")},
        {TEXT("PS"), TEXT("Filistin"), TEXT("Doğu Kudüs (talep edilen); Ramallah (idari)"), TEXT("Asya")},
        {TEXT("PH"), TEXT("Filipinler"), TEXT("Manila"), TEXT("Asya")},
        {TEXT("QA"), TEXT("Katar"), TEXT("Doha"), TEXT("Asya")},
        {TEXT("SA"), TEXT("Suudi Arabistan"), TEXT("Riyad"), TEXT("Asya")},
        {TEXT("SG"), TEXT("Singapur"), TEXT("Singapur"), TEXT("Asya")},
        {TEXT("KR"), TEXT("Güney Kore"), TEXT("Seul"), TEXT("Asya")},
        {TEXT("LK"), TEXT("Sri Lanka"), TEXT("Sri Jayawardenepura Kotte"), TEXT("Asya")},
        {TEXT("SY"), TEXT("Suriye"), TEXT("Şam"), TEXT("Asya")},
        {TEXT("TJ"), TEXT("Tacikistan"), TEXT("Duşanbe"), TEXT("Asya")},
        {TEXT("TH"), TEXT("Tayland"), TEXT("Bangkok"), TEXT("Asya")},
        {TEXT("TL"), TEXT("Doğu Timor"), TEXT("Dili"), TEXT("Asya")},
        {TEXT("TR"), TEXT("Türkiye"), TEXT("Ankara"), TEXT("Asya / Avrupa")},
        {TEXT("TM"), TEXT("Türkmenistan"), TEXT("Aşkabat"), TEXT("Asya")},
        {TEXT("AE"), TEXT("Birleşik Arap Emirlikleri"), TEXT("Abu Dabi"), TEXT("Asya")},
        {TEXT("UZ"), TEXT("Özbekistan"), TEXT("Taşkent"), TEXT("Asya")},
        {TEXT("VN"), TEXT("Vietnam"), TEXT("Hanoi"), TEXT("Asya")},
        {TEXT("YE"), TEXT("Yemen"), TEXT("Sana"), TEXT("Asya")},
        {TEXT("AL"), TEXT("Arnavutluk"), TEXT("Tiran"), TEXT("Avrupa")},
        {TEXT("AD"), TEXT("Andorra"), TEXT("Andorra la Vella"), TEXT("Avrupa")},
        {TEXT("AT"), TEXT("Avusturya"), TEXT("Viyana"), TEXT("Avrupa")},
        {TEXT("BY"), TEXT("Belarus"), TEXT("Minsk"), TEXT("Avrupa")},
        {TEXT("BE"), TEXT("Belçika"), TEXT("Brüksel"), TEXT("Avrupa")},
        {TEXT("BA"), TEXT("Bosna-Hersek"), TEXT("Saraybosna"), TEXT("Avrupa")},
        {TEXT("BG"), TEXT("Bulgaristan"), TEXT("Sofya"), TEXT("Avrupa")},
        {TEXT("HR"), TEXT("Hırvatistan"), TEXT("Zagreb"), TEXT("Avrupa")},
        {TEXT("CZ"), TEXT("Çekya"), TEXT("Prag"), TEXT("Avrupa")},
        {TEXT("DK"), TEXT("Danimarka"), TEXT("Kopenhag"), TEXT("Avrupa")},
        {TEXT("EE"), TEXT("Estonya"), TEXT("Tallinn"), TEXT("Avrupa")},
        {TEXT("FI"), TEXT("Finlandiya"), TEXT("Helsinki"), TEXT("Avrupa")},
        {TEXT("FR"), TEXT("Fransa"), TEXT("Paris"), TEXT("Avrupa")},
        {TEXT("DE"), TEXT("Almanya"), TEXT("Berlin"), TEXT("Avrupa")},
        {TEXT("GR"), TEXT("Yunanistan"), TEXT("Atina"), TEXT("Avrupa")},
        {TEXT("HU"), TEXT("Macaristan"), TEXT("Budapeşte"), TEXT("Avrupa")},
        {TEXT("IS"), TEXT("İzlanda"), TEXT("Reykjavik"), TEXT("Avrupa")},
        {TEXT("IE"), TEXT("İrlanda"), TEXT("Dublin"), TEXT("Avrupa")},
        {TEXT("IT"), TEXT("İtalya"), TEXT("Roma"), TEXT("Avrupa")},
        {TEXT("LV"), TEXT("Letonya"), TEXT("Riga"), TEXT("Avrupa")},
        {TEXT("LI"), TEXT("Lihtenştayn"), TEXT("Vaduz"), TEXT("Avrupa")},
        {TEXT("LT"), TEXT("Litvanya"), TEXT("Vilnius"), TEXT("Avrupa")},
        {TEXT("LU"), TEXT("Lüksemburg"), TEXT("Lüksemburg"), TEXT("Avrupa")},
        {TEXT("MT"), TEXT("Malta"), TEXT("Valletta"), TEXT("Avrupa")},
        {TEXT("MD"), TEXT("Moldova"), TEXT("Kişinev"), TEXT("Avrupa")},
        {TEXT("MC"), TEXT("Monako"), TEXT("Monako"), TEXT("Avrupa")},
        {TEXT("ME"), TEXT("Karadağ"), TEXT("Podgorica"), TEXT("Avrupa")},
        {TEXT("NL"), TEXT("Hollanda"), TEXT("Amsterdam"), TEXT("Avrupa")},
        {TEXT("MK"), TEXT("Kuzey Makedonya"), TEXT("Üsküp"), TEXT("Avrupa")},
        {TEXT("NO"), TEXT("Norveç"), TEXT("Oslo"), TEXT("Avrupa")},
        {TEXT("PL"), TEXT("Polonya"), TEXT("Varşova"), TEXT("Avrupa")},
        {TEXT("PT"), TEXT("Portekiz"), TEXT("Lizbon"), TEXT("Avrupa")},
        {TEXT("RO"), TEXT("Romanya"), TEXT("Bükreş"), TEXT("Avrupa")},
        {TEXT("RU"), TEXT("Rusya"), TEXT("Moskova"), TEXT("Asya / Avrupa")},
        {TEXT("SM"), TEXT("San Marino"), TEXT("San Marino"), TEXT("Avrupa")},
        {TEXT("RS"), TEXT("Sırbistan"), TEXT("Belgrad"), TEXT("Avrupa")},
        {TEXT("SK"), TEXT("Slovakya"), TEXT("Bratislava"), TEXT("Avrupa")},
        {TEXT("SI"), TEXT("Slovenya"), TEXT("Ljubljana"), TEXT("Avrupa")},
        {TEXT("ES"), TEXT("İspanya"), TEXT("Madrid"), TEXT("Avrupa")},
        {TEXT("SE"), TEXT("İsveç"), TEXT("Stockholm"), TEXT("Avrupa")},
        {TEXT("CH"), TEXT("İsviçre"), TEXT("Bern (federal şehir)"), TEXT("Avrupa")},
        {TEXT("UA"), TEXT("Ukrayna"), TEXT("Kyiv"), TEXT("Avrupa")},
        {TEXT("GB"), TEXT("Birleşik Krallık"), TEXT("Londra"), TEXT("Avrupa")},
        {TEXT("VA"), TEXT("Vatikan"), TEXT("Vatikan"), TEXT("Avrupa")},
        {TEXT("AG"), TEXT("Antigua ve Barbuda"), TEXT("Saint John's"), TEXT("Kuzey Amerika")},
        {TEXT("BS"), TEXT("Bahamalar"), TEXT("Nassau"), TEXT("Kuzey Amerika")},
        {TEXT("BB"), TEXT("Barbados"), TEXT("Bridgetown"), TEXT("Kuzey Amerika")},
        {TEXT("BZ"), TEXT("Belize"), TEXT("Belmopan"), TEXT("Kuzey Amerika")},
        {TEXT("CA"), TEXT("Kanada"), TEXT("Ottawa"), TEXT("Kuzey Amerika")},
        {TEXT("CR"), TEXT("Kosta Rika"), TEXT("San José"), TEXT("Kuzey Amerika")},
        {TEXT("CU"), TEXT("Küba"), TEXT("Havana"), TEXT("Kuzey Amerika")},
        {TEXT("DM"), TEXT("Dominika"), TEXT("Roseau"), TEXT("Kuzey Amerika")},
        {TEXT("DO"), TEXT("Dominik Cumhuriyeti"), TEXT("Santo Domingo"), TEXT("Kuzey Amerika")},
        {TEXT("SV"), TEXT("El Salvador"), TEXT("San Salvador"), TEXT("Kuzey Amerika")},
        {TEXT("GD"), TEXT("Grenada"), TEXT("Saint George's"), TEXT("Kuzey Amerika")},
        {TEXT("GT"), TEXT("Guatemala"), TEXT("Guatemala"), TEXT("Kuzey Amerika")},
        {TEXT("HT"), TEXT("Haiti"), TEXT("Port-au-Prince"), TEXT("Kuzey Amerika")},
        {TEXT("HN"), TEXT("Honduras"), TEXT("Tegucigalpa"), TEXT("Kuzey Amerika")},
        {TEXT("JM"), TEXT("Jamaika"), TEXT("Kingston"), TEXT("Kuzey Amerika")},
        {TEXT("MX"), TEXT("Meksika"), TEXT("Meksiko"), TEXT("Kuzey Amerika")},
        {TEXT("NI"), TEXT("Nikaragua"), TEXT("Managua"), TEXT("Kuzey Amerika")},
        {TEXT("PA"), TEXT("Panama"), TEXT("Panama"), TEXT("Kuzey Amerika")},
        {TEXT("KN"), TEXT("Saint Kitts ve Nevis"), TEXT("Basseterre"), TEXT("Kuzey Amerika")},
        {TEXT("LC"), TEXT("Saint Lucia"), TEXT("Castries"), TEXT("Kuzey Amerika")},
        {TEXT("VC"), TEXT("Saint Vincent ve Grenadinler"), TEXT("Kingstown"), TEXT("Kuzey Amerika")},
        {TEXT("TT"), TEXT("Trinidad ve Tobago"), TEXT("Port of Spain"), TEXT("Kuzey Amerika")},
        {TEXT("US"), TEXT("Amerika Birleşik Devletleri"), TEXT("Washington, DC"), TEXT("Kuzey Amerika")},
        {TEXT("AR"), TEXT("Arjantin"), TEXT("Buenos Aires"), TEXT("Güney Amerika")},
        {TEXT("BO"), TEXT("Bolivya"), TEXT("Sucre / La Paz"), TEXT("Güney Amerika")},
        {TEXT("BR"), TEXT("Brezilya"), TEXT("Brasília"), TEXT("Güney Amerika")},
        {TEXT("CL"), TEXT("Şili"), TEXT("Santiago"), TEXT("Güney Amerika")},
        {TEXT("CO"), TEXT("Kolombiya"), TEXT("Bogotá"), TEXT("Güney Amerika")},
        {TEXT("EC"), TEXT("Ekvador"), TEXT("Quito"), TEXT("Güney Amerika")},
        {TEXT("GY"), TEXT("Guyana"), TEXT("Georgetown"), TEXT("Güney Amerika")},
        {TEXT("PY"), TEXT("Paraguay"), TEXT("Asunción"), TEXT("Güney Amerika")},
        {TEXT("PE"), TEXT("Peru"), TEXT("Lima"), TEXT("Güney Amerika")},
        {TEXT("SR"), TEXT("Surinam"), TEXT("Paramaribo"), TEXT("Güney Amerika")},
        {TEXT("UY"), TEXT("Uruguay"), TEXT("Montevideo"), TEXT("Güney Amerika")},
        {TEXT("VE"), TEXT("Venezuela"), TEXT("Caracas"), TEXT("Güney Amerika")},
        {TEXT("AU"), TEXT("Avustralya"), TEXT("Canberra"), TEXT("Okyanusya")},
        {TEXT("FJ"), TEXT("Fiji"), TEXT("Suva"), TEXT("Okyanusya")},
        {TEXT("KI"), TEXT("Kiribati"), TEXT("Güney Tarawa"), TEXT("Okyanusya")},
        {TEXT("MH"), TEXT("Marshall Adaları"), TEXT("Majuro"), TEXT("Okyanusya")},
        {TEXT("FM"), TEXT("Mikronezya Federal Devletleri"), TEXT("Palikir"), TEXT("Okyanusya")},
        {TEXT("NR"), TEXT("Nauru"), TEXT("Yaren (fiili)"), TEXT("Okyanusya")},
        {TEXT("NZ"), TEXT("Yeni Zelanda"), TEXT("Wellington"), TEXT("Okyanusya")},
        {TEXT("PW"), TEXT("Palau"), TEXT("Ngerulmud"), TEXT("Okyanusya")},
        {TEXT("PG"), TEXT("Papua Yeni Gine"), TEXT("Port Moresby"), TEXT("Okyanusya")},
        {TEXT("WS"), TEXT("Samoa"), TEXT("Apia"), TEXT("Okyanusya")},
        {TEXT("SB"), TEXT("Solomon Adaları"), TEXT("Honiara"), TEXT("Okyanusya")},
        {TEXT("TO"), TEXT("Tonga"), TEXT("Nukuʻalofa"), TEXT("Okyanusya")},
        {TEXT("TV"), TEXT("Tuvalu"), TEXT("Funafuti"), TEXT("Okyanusya")},
        {TEXT("VU"), TEXT("Vanuatu"), TEXT("Port Vila"), TEXT("Okyanusya")}
    };
    return Rows;
}

namespace
{
struct FCoalition { FGCivilCountry Entity; TArray<FString> Members; };
const TArray<FCoalition>& Coalitions()
{
    static const TArray<FCoalition> Data = {
        {{TEXT("EMU"),TEXT("Avrupa Mikrodevletler Birliği"),TEXT("Ortak yönetim (kurgusal)"),TEXT("Avrupa")},{TEXT("AD"),TEXT("LI"),TEXT("SM"),TEXT("VA")}},
        {{TEXT("AIA"),TEXT("Afrika Ada İttifakı"),TEXT("Ortak yönetim (kurgusal)"),TEXT("Afrika")},{TEXT("CV"),TEXT("KM"),TEXT("ST"),TEXT("SC")}},
        {{TEXT("CBF"),TEXT("Karayip Federasyonu"),TEXT("Ortak yönetim (kurgusal)"),TEXT("Kuzey Amerika")},{TEXT("AG"),TEXT("BB"),TEXT("DM"),TEXT("GD"),TEXT("KN"),TEXT("LC"),TEXT("VC")}},
        {{TEXT("PIC"),TEXT("Pasifik Adaları Konfederasyonu"),TEXT("Ortak yönetim (kurgusal)"),TEXT("Okyanusya")},{TEXT("KI"),TEXT("MH"),TEXT("FM"),TEXT("NR"),TEXT("PW"),TEXT("WS"),TEXT("TO"),TEXT("TV")}}
    };
    return Data;
}
}

FString FGCivilStrategy::ResolveEntity(const FString& CountryCode)
{
    for (const auto& Group : Coalitions())
        if (Group.Members.Contains(CountryCode)) return Group.Entity.Code;
    return CountryCode;
}

TArray<FString> FGCivilStrategy::CoalitionMembers(const FString& EntityCode)
{
    for (const auto& Group : Coalitions())
        if (Group.Entity.Code == EntityCode) return Group.Members;
    return {};
}

const TArray<FGCivilCountry>& FGCivilStrategy::PlayableEntities()
{
    static const TArray<FGCivilCountry> Entities = []()
    {
        TArray<FGCivilCountry> Result;
        for (const auto& Country : Countries())
            if (ResolveEntity(Country.Code) == Country.Code) Result.Add(Country);
        for (const auto& Group : Coalitions()) Result.Add(Group.Entity);
        return Result;
    }();
    return Entities;
}

TMap<FString, FGCivilState> FGCivilStrategy::CreateCampaign()
{
    TMap<FString, FGCivilState> Result;
    for (const auto& Country : Countries())
    {
        int32 Seed = 0;
        for (TCHAR C : Country.Code) Seed = Seed * 31 + C;
        FGCivilState State;
        State.Development = 35 + Seed % 51;
        State.Education = 40 + (Seed * 7) % 51;
        State.Infrastructure = 30 + (Seed * 11) % 61;
        State.Treasury = 100000 + (Seed * 13) % 400000;
        const FString Code = ResolveEntity(Country.Code);
        if (FGCivilState* Existing = Result.Find(Code))
        {
            Existing->Treasury += State.Treasury;
            Existing->Education += State.Education;
            Existing->Infrastructure += State.Infrastructure;
            Existing->Development += State.Development;
        }
        else Result.Add(Code, State);
    }
    for (const auto& Group : Coalitions())
    {
        auto& State = Result.FindChecked(Group.Entity.Code);
        const int32 Count = Group.Members.Num();
        State.Education /= Count;
        State.Infrastructure /= Count;
        State.Development /= Count;
    }
    Result.FindChecked(TEXT("EMU")).IncomeBonus=20;
    Result.FindChecked(TEXT("AIA")).FoodBonus=25;
    Result.FindChecked(TEXT("CBF")).GoodsBonus=20;
    Result.FindChecked(TEXT("PIC")).MaterialsBonus=30;
    return Result;
}

int64 FGCivilStrategy::DailyIncome(const FGCivilState& S) { return int64(1000+S.Development*50)*(100+S.IncomeBonus)/100; }
int32 FGCivilStrategy::DailyFood(const FGCivilState& S) { return S.Farms*20*(100+S.FoodBonus)/100; }
int32 FGCivilStrategy::DailyMaterials(const FGCivilState& S) { return (10+S.Infrastructure/10)*(100+S.MaterialsBonus)/100; }
int32 FGCivilStrategy::DailyGoodsCapacity(const FGCivilState& S) { return S.Workshops*5*(100+S.GoodsBonus)/100; }

bool FGCivilStrategy::Invest(FGCivilState& State, EGCivilInvestment Field)
{
    int32* Score = nullptr;
    switch (Field)
    {
        case EGCivilInvestment::Education: Score = &State.Education; break;
        case EGCivilInvestment::Infrastructure: Score = &State.Infrastructure; break;
        case EGCivilInvestment::Development: Score = &State.Development; break;
        default: return false;
    }
    if (State.Treasury < 10000 || *Score < 0 || *Score >= 100) return false;
    State.Treasury -= 10000;
    *Score = FMath::Min(100, *Score + 5);
    return true;
}

bool FGCivilStrategy::Advance(FGCivilState& State)
{
    if (State.Day < 1 || State.Day == MAX_int32 || State.Treasury < 0 ||
        State.Development < 0 || State.Development > 100) return false;
    if (State.Infrastructure<0 || State.Infrastructure>100 || State.IncomeBonus<0 || State.IncomeBonus>30 || State.FoodBonus<0 || State.FoodBonus>30 || State.MaterialsBonus<0 || State.MaterialsBonus>30 || State.GoodsBonus<0 || State.GoodsBonus>30) return false;
    const int64 Income = DailyIncome(State);
    if (State.Treasury > MAX_int64 - Income) return false;
    if (State.Farms < 1 || State.Farms > 100 || State.Workshops < 1 || State.Workshops > 100 ||
        State.Food < 0 || State.Materials < 0 || State.ConsumerGoods < 0 ||
        State.Food > MAX_int64-3000 || State.Materials > MAX_int64-2000 || State.ConsumerGoods > MAX_int64-2000) return false;
    if (State.BuildQueue.Num()>5) return false;
    int32 PendingFarms=0, PendingWorkshops=0;
    for (const auto& Job : State.BuildQueue)
    {
        if (Job.DaysLeft<1 || Job.DaysLeft>(Job.bFarm?3:5)) return false;
        if (Job.bFarm) ++PendingFarms; else ++PendingWorkshops;
    }
    if (State.Farms+PendingFarms>100 || State.Workshops+PendingWorkshops>100) return false;
    ++State.Day;
    State.Treasury += Income;
    State.Food += DailyFood(State);
    State.Materials += DailyMaterials(State);
    const int64 Output = FMath::Min<int64>(State.Materials/2, DailyGoodsCapacity(State));
    State.Materials -= Output*2;
    State.ConsumerGoods += Output;
    // One construction crew; production uses completed facilities only.
    if (!State.BuildQueue.IsEmpty())
    {
        auto& Job=State.BuildQueue[0];
        if (--Job.DaysLeft==0)
        {
            if (Job.bFarm) ++State.Farms; else ++State.Workshops;
            State.BuildQueue.RemoveAt(0);
        }
    }
    return true;
}

bool FGCivilStrategy::CanBuild(const FGCivilState& State, bool bFarm)
{
    int32 Count=bFarm?State.Farms:State.Workshops;
    for(const auto& Job:State.BuildQueue) if(Job.bFarm==bFarm) ++Count;
    return Count>=1 && Count<100 && State.BuildQueue.Num()<5 &&
        State.Treasury>=20000 && State.Materials>=50;
}

bool FGCivilStrategy::Build(FGCivilState& State, bool bFarm)
{
    if(!CanBuild(State,bFarm)) return false;
    State.Treasury-=20000;
    State.Materials-=50;
    State.BuildQueue.Add(FGCivilBuildJob{bFarm,bFarm?3:5});
    return true;
}

bool FGCivilStrategy::CancelBuild(FGCivilState& State,int32 Index)
{
    if(!State.BuildQueue.IsValidIndex(Index)) return false;
    const auto& Job=State.BuildQueue[Index];
    const int32 Duration=Job.bFarm?3:5;
    if(Job.DaysLeft<1 || Job.DaysLeft>Duration) return false;
    // Refund the unspent fraction; queued jobs have not spent any resources.
    const int64 Money=20000LL*Job.DaysLeft/Duration;
    const int64 Materials=50LL*Job.DaysLeft/Duration;
    if(State.Treasury<0 || State.Materials<0 || State.Treasury>MAX_int64-Money || State.Materials>MAX_int64-Materials) return false;
    State.Treasury+=Money;
    State.Materials+=Materials;
    State.BuildQueue.RemoveAt(Index);
    return true;
}

int32 FGCivilStrategy::ResourcePrice(EGCivilResource Resource)
{
    switch(Resource)
    {
        case EGCivilResource::Food: return 30;
        case EGCivilResource::Materials: return 60;
        case EGCivilResource::ConsumerGoods: return 150;
        default: return 0;
    }
}

namespace
{
int64 FGCivilState::* ResourceStock(EGCivilResource Resource)
{
    switch(Resource)
    {
        case EGCivilResource::Food: return &FGCivilState::Food;
        case EGCivilResource::Materials: return &FGCivilState::Materials;
        case EGCivilResource::ConsumerGoods: return &FGCivilState::ConsumerGoods;
        default: return nullptr;
    }
}
}

int64 FGCivilStrategy::Stock(const FGCivilState& State, EGCivilResource Resource)
{
    const auto Field=ResourceStock(Resource);
    return Field ? State.*Field : 0;
}

int32 FGCivilStrategy::Quote(const FGCivilState& Seller, EGCivilResource Resource, bool bAgreement)
{
    const int32 Base=ResourcePrice(Resource);
    if(Base<=0) return 0;
    const int64 Supply=FMath::Clamp<int64>(Stock(Seller,Resource),0,400);
    // Fictional local market: 150% at zero stock, 100% at 200, 50% at 400.
    const int32 Market = FMath::Max(1, int32(int64(Base)*(600-Supply)/400));
    return bAgreement ? FMath::Max(1, Market*90/100) : Market;
}

bool FGCivilStrategy::CanTrade(const FGCivilState& Buyer, const FGCivilState& Seller, EGCivilResource Resource, int32 Quantity, bool bAgreement)
{
    const auto Field=ResourceStock(Resource);
    const int32 Price=Quote(Seller,Resource,bAgreement);
    if(&Buyer==&Seller || !Field || Quantity<=0 || Quantity>10000 || Price<=0) return false;
    const int64 Cost=int64(Price)*Quantity;
    return Buyer.Treasury>=Cost && Seller.Treasury>=0 && Seller.Treasury<=MAX_int64-Cost &&
        Seller.*Field>=Quantity && Buyer.*Field>=0 && Buyer.*Field<=MAX_int64-Quantity;
}

bool FGCivilStrategy::Trade(FGCivilState& Buyer, FGCivilState& Seller, EGCivilResource Resource, int32 Quantity, bool bAgreement)
{
    if(!CanTrade(Buyer,Seller,Resource,Quantity,bAgreement)) return false;
    const auto Field=ResourceStock(Resource);
    const int64 Cost=int64(Quote(Seller,Resource,bAgreement))*Quantity;
    Buyer.Treasury-=Cost;
    Seller.Treasury+=Cost;
    Buyer.*Field+=Quantity;
    Seller.*Field-=Quantity;
    return true;
}
