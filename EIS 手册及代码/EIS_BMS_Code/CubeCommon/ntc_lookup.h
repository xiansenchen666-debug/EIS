#ifndef __NTC_LOOKUP_H__
#define __NTC_LOOKUP_H__

#include <stdbool.h>
#include <stdint.h>

/* Both approved R-T tables cover the declared sensor operating range with
 * one nominal resistance entry per integer degree Celsius.
 */
#define NTC_LOOKUP_MIN_TEMP_C       (-40)
#define NTC_LOOKUP_MAX_TEMP_C       (125)
#define NTC_LOOKUP_TABLE_LENGTH     (166u)
#define NTC_CELL_MAX_RESISTANCE_OHM (200789u) /* -40 C */
#define NTC_CELL_MIN_RESISTANCE_OHM (534u)    /* 125 C */

/* Convert resistance to 0.1 C using the nominal table from the corresponding
 * approved component manual.  A resistance outside the documented
 * -40..125 C table is rejected so an open/short cannot be reported as a
 * plausible endpoint temperature.
 */
bool NTC_LookupCellResistanceDeciC(
    uint32_t resistance_ohm,
    int16_t *temperature_deci_c);
bool NTC_LookupMosResistanceDeciC(
    uint32_t resistance_ohm,
    int16_t *temperature_deci_c);

#endif /* __NTC_LOOKUP_H__ */
