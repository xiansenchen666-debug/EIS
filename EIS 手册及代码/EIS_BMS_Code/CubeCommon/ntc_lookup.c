#include "ntc_lookup.h"
#include <stddef.h>

/* Cell NTC: CWF1 10KF3435-B2, Kemit.
 * Source: nominal Rcen column in the approved 5114020002621 manual.
 * Index 0 is -40 C, index 165 is 125 C; values are ohms.
 */
static const uint32_t sCellNtcResistanceOhm[NTC_LOOKUP_TABLE_LENGTH] =
{
    200789u, 189870u, 179615u, 169978u, 160919u, 152400u, 144385u, 136841u,
    129737u, 123046u, 116741u, 110762u, 105127u, 99814u, 94802u, 90072u,
    85608u, 81392u, 77409u, 73645u, 70087u, 66734u, 63561u, 60557u,
    57712u, 55017u, 52464u, 50043u, 47748u, 45570u, 43504u, 41540u,
    39676u, 37905u, 36224u, 34626u, 33107u, 31664u, 30291u, 28985u,
    27743u, 26548u, 25412u, 24331u, 23303u, 22325u, 21394u, 20507u,
    19662u, 18857u, 18090u, 17359u, 16662u, 15996u, 15362u, 14756u,
    14177u, 13625u, 13097u, 12593u, 12111u, 11651u, 11210u, 10789u,
    10386u, 10000u, 9631u, 9274u, 8933u, 8606u, 8294u, 7995u,
    7708u, 7434u, 7171u, 6919u, 6677u, 6445u, 6223u, 6010u,
    5805u, 5609u, 5420u, 5239u, 5065u, 4898u, 4737u, 4583u,
    4434u, 4292u, 4154u, 4021u, 3892u, 3768u, 3648u, 3533u,
    3422u, 3315u, 3212u, 3113u, 3017u, 2925u, 2836u, 2750u,
    2667u, 2587u, 2510u, 2435u, 2363u, 2293u, 2226u, 2161u,
    2098u, 2038u, 1979u, 1922u, 1868u, 1815u, 1764u, 1714u,
    1666u, 1620u, 1575u, 1531u, 1489u, 1448u, 1409u, 1372u,
    1335u, 1300u, 1265u, 1232u, 1200u, 1168u, 1138u, 1108u,
    1080u, 1052u, 1026u, 1000u, 974u, 950u, 926u, 903u,
    880u, 859u, 838u, 817u, 797u, 778u, 759u, 741u,
    724u, 706u, 690u, 674u, 658u, 642u, 627u, 613u,
    599u, 585u, 572u, 559u, 546u, 534u
};

/* MOS NTC: TSM1A103F34D1RZ, Thinking.
 * Source: nominal Rnor column in the approved 5114010001931 manual.
 * Index 0 is -40 C, index 165 is 125 C; values are ohms.
 */
static const uint32_t sMosNtcResistanceOhm[NTC_LOOKUP_TABLE_LENGTH] =
{
    204470u, 193260u, 182760u, 172910u, 163650u, 154940u, 146740u, 139020u,
    131730u, 124870u, 118390u, 112280u, 106510u, 101070u, 95932u, 91083u,
    86505u, 82182u, 78100u, 74245u, 70603u, 67163u, 63911u, 60838u,
    57932u, 55183u, 52583u, 50123u, 47794u, 45588u, 43499u, 41518u,
    39641u, 37861u, 36172u, 34569u, 33047u, 31601u, 30227u, 28921u,
    27680u, 26499u, 25375u, 24305u, 23286u, 22316u, 21391u, 20510u,
    19670u, 18869u, 18104u, 17375u, 16679u, 16014u, 15379u, 14773u,
    14194u, 13640u, 13111u, 12605u, 12122u, 11659u, 11217u, 10793u,
    10388u, 10000u, 9629u, 9273u, 8932u, 8606u, 8294u, 7994u,
    7707u, 7432u, 7168u, 6915u, 6672u, 6439u, 6216u, 6001u,
    5795u, 5598u, 5408u, 5226u, 5050u, 4882u, 4720u, 4565u,
    4415u, 4271u, 4133u, 4000u, 3872u, 3749u, 3630u, 3516u,
    3406u, 3300u, 3198u, 3099u, 3004u, 2913u, 2824u, 2739u,
    2657u, 2578u, 2502u, 2428u, 2356u, 2288u, 2221u, 2157u,
    2095u, 2035u, 1977u, 1921u, 1867u, 1814u, 1764u, 1714u,
    1667u, 1621u, 1576u, 1533u, 1492u, 1451u, 1412u, 1374u,
    1338u, 1302u, 1268u, 1234u, 1202u, 1170u, 1140u, 1111u,
    1082u, 1054u, 1027u, 1001u, 976u, 951u, 928u, 905u,
    882u, 860u, 839u, 819u, 799u, 780u, 761u, 743u,
    725u, 708u, 692u, 675u, 660u, 645u, 630u, 616u,
    602u, 588u, 575u, 563u, 550u, 538u
};

static bool NTC_LookupResistanceDeciC(
    uint32_t resistance_ohm,
    const uint32_t resistance_table[NTC_LOOKUP_TABLE_LENGTH],
    int16_t *temperature_deci_c)
{
    uint16_t left;
    uint16_t right;
    uint16_t mid;
    uint32_t resistance_left;
    uint32_t resistance_right;
    uint32_t interval_ohm;
    uint32_t offset_ohm;

    if ((resistance_table == NULL) || (temperature_deci_c == NULL) ||
        (resistance_ohm == 0u))
    {
        return false;
    }

    if ((resistance_ohm > resistance_table[0]) ||
        (resistance_ohm < resistance_table[NTC_LOOKUP_TABLE_LENGTH - 1u]))
    {
        return false;
    }
    if (resistance_ohm == resistance_table[0])
    {
        *temperature_deci_c = (int16_t)(NTC_LOOKUP_MIN_TEMP_C * 10);
        return true;
    }
    if (resistance_ohm == resistance_table[NTC_LOOKUP_TABLE_LENGTH - 1u])
    {
        *temperature_deci_c = (int16_t)(NTC_LOOKUP_MAX_TEMP_C * 10);
        return true;
    }

    /* NTC resistance decreases monotonically as temperature rises. */
    left = 0u;
    right = NTC_LOOKUP_TABLE_LENGTH - 1u;
    while ((right - left) > 1u)
    {
        mid = (uint16_t)((left + right) / 2u);
        if (resistance_ohm >= resistance_table[mid])
        {
            right = mid;
        }
        else
        {
            left = mid;
        }
    }

    resistance_left = resistance_table[left];
    resistance_right = resistance_table[right];
    interval_ohm = resistance_left - resistance_right;
    offset_ohm = resistance_left - resistance_ohm;

    *temperature_deci_c =
        (int16_t)((NTC_LOOKUP_MIN_TEMP_C + (int16_t)left) * 10);
    *temperature_deci_c += (int16_t)(
        ((offset_ohm * 10u) + (interval_ohm / 2u)) / interval_ohm);
    return true;
}

bool NTC_LookupCellResistanceDeciC(
    uint32_t resistance_ohm,
    int16_t *temperature_deci_c)
{
    return NTC_LookupResistanceDeciC(
        resistance_ohm,
        sCellNtcResistanceOhm,
        temperature_deci_c);
}

bool NTC_LookupMosResistanceDeciC(
    uint32_t resistance_ohm,
    int16_t *temperature_deci_c)
{
    return NTC_LookupResistanceDeciC(
        resistance_ohm,
        sMosNtcResistanceOhm,
        temperature_deci_c);
}
