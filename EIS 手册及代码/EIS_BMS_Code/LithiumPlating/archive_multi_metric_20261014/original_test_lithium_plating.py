"""Replay real spectra through actual C core + C firmware service + PC decoder."""
import base64
import ctypes as ct
import json
from pathlib import Path
import re
import sys
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'LithiumPlating'))
sys.path.append(str(ROOT.parent/'tools'))
from native_build import build,SSP
from validate_mcu import Point,Context,Result,Work,replay
import plating_protocol as wire

STUBS=r'''
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "SSP_LITHIUM_PLATING_SERVICE.h"
#define DR19_LP_BASELINE_CELL_MATCH 0u
#define DR19_LP_SOH_CALIBRATED 0u
#define DR19_LP_REST_MS 1800000u
#define DR19_LP_REST_CURRENT_MA 30.0f
typedef struct {float frequency_hz,real,imag,magnitude,phase;} tSSPEisResult_t;
static struct {struct {int8_t t_min;} FeatTemp;struct {uint8_t soc,soh,soc_stat;} FeatSOC;} gDataCenter;
static uint32_t tick;
static bool busy;
static LP_Point buffer[96];
static uint8_t live_count;
static uint32_t sys_gettick(void){return tick;}
static bool SSP_EIS_IsMeasuringExclusive(void){return busy;}
static bool SSP_EIS_IsBqReady(void){return true;}
static bool DataCenter_IsCurrentSampleFreshValid(void){return true;}
static bool DataCenter_AreNtcSamplesFreshValid(void){return true;}
static int32_t DataCenter_GetBqProtectionCurrentMa(void){return 0;}
static uint8_t SSP_EIS_GetCellCount(void){return 6u;}
static uint8_t SSP_EIS_GetSweepPointCount(void){return live_count;}
static bool SSP_EIS_GetSweepResult(uint8_t i,uint16_t ch,tSSPEisResult_t *o){
    (void)ch;if(i>=live_count)return false;o->frequency_hz=buffer[i].hz;o->real=buffer[i].real;o->imag=buffer[i].imag;return true;
}
static bool SSP_EIS_ReplayBegin(void){return !busy;}
static LP_Point *SSP_EIS_ReplayBuffer(void){return buffer;}
'''
WRAPPER=r'''
void test_reset(void){tick=0;busy=false;gDataCenter.FeatTemp.t_min=25;gDataCenter.FeatSOC.soc=50;gDataCenter.FeatSOC.soh=90;gDataCenter.FeatSOC.soc_stat=1;SSP_LP_Init();}
void test_write(const unsigned char *p){memcpy(&gLP_ReplayRequest,p,sizeof(gLP_ReplayRequest));SSP_LP_ReplayWritten();}
void test_ack(unsigned char *p){memcpy(p,&gLP_ReplayAck,sizeof(gLP_ReplayAck));}
void test_summary(unsigned char *p){memcpy(p,&gLP_CudSummary,sizeof(gLP_CudSummary));}
void test_detail(unsigned char *p){gLP_CudSelector=0;SSP_LP_RefreshDetail();memcpy(p,&gLP_CudDetail,sizeof(gLP_CudDetail));}
void test_tick(unsigned n){unsigned i;for(i=0;i<n;i++){tick+=10;SSP_LP_Process();}}
void test_busy(int value){busy=(value!=0);}
void test_live(const LP_Point *p,unsigned n){unsigned i;live_count=(uint8_t)n;memcpy(buffer,p,n*sizeof(LP_Point));for(i=0;i<1801;i++){tick+=1000;SSP_LP_Process();}SSP_LP_BeginScan();SSP_LP_PointReady(.1f);}
unsigned test_sizes(void){return sizeof(LP_CudSummary)==232u && sizeof(LP_CudDetail)==146u && sizeof(LP_ReplayRequest)==64u && sizeof(LP_ReplayAck)==12u;}
'''

class PlatingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder=tempfile.TemporaryDirectory(prefix='lp_test_');folder=Path(cls.folder.name)
        source=(SSP/'SSP_LITHIUM_PLATING_SERVICE.c').read_text(encoding='utf8')
        source=re.sub(r'^#include[^\r\n]*','',source,flags=re.M)
        testc=folder/'harness.c';testc.write_text(STUBS+source+'\n#include "SSP_LITHIUM_PLATING.c"\n'+WRAPPER,encoding='utf8')
        cls.lib=ct.CDLL(str(build(folder,testc,['test_reset','test_write','test_ack','test_summary','test_detail','test_tick','test_busy','test_live','test_sizes'])))
        cls.lib.LP_Begin.argtypes=[ct.POINTER(Point),ct.c_uint16,ct.POINTER(Result),ct.POINTER(Work)]
        cls.lib.LP_Step.argtypes=[ct.POINTER(Result),ct.POINTER(Work)];cls.lib.LP_Step.restype=ct.c_uint8
        cls.lib.LP_Classify.argtypes=[ct.POINTER(Context),ct.POINTER(Result)]
        cls.spectra=json.loads((ROOT.parent/'tools/plating_validation_data/sustech_spectra.json').read_text(encoding='utf8'))
    @classmethod
    def tearDownClass(cls):
        import _ctypes
        _ctypes.FreeLibrary(cls.lib._handle);del cls.lib;cls.folder.cleanup()
    def setUp(self):self.lib.test_reset()
    def raw(self,name,n):
        out=(ct.c_ubyte*n)();getattr(self.lib,name)(out);return bytes(out)
    def send(self,op,points=(),offset=0,soh=90.6):
        p=wire.replay_packet(op,points,offset,25,50,soh)
        self.lib.test_write((ct.c_ubyte*len(p)).from_buffer_copy(p))
        return wire.decode_ack(self.raw('test_ack',12),op)
    def sample(self,cell='46931',soh=90.6):
        return next(s for s in self.spectra if s['stage']=='followup' and s['cell']==cell and s['soh']==soh)
    def test_wire_sizes(self):self.assertEqual(self.lib.test_sizes(),1)
    def test_replay_actual_firmware_and_pc_decoder(self):
        points,_=wire.prepare_points(self.sample()['points'])
        self.send(1,offset=1)
        for offset in range(0,len(points),4):self.send(2,points[offset:offset+4],offset)
        self.send(3);self.lib.test_tick(150)
        summary=wire.decode_summary(self.raw('test_summary',232));detail=wire.decode_detail(self.raw('test_detail',146))
        self.assertEqual(summary['cells'][0]['status'],4);self.assertTrue(summary['replay']);self.assertTrue(summary['conditions_assumed'])
        self.assertTrue(detail['trigger_mask'] if 'trigger_mask' in detail else any(m['triggered'] for m in detail['metrics']))
        self.assertEqual(detail['sequence'],summary['sequence'])
        direct=replay(self.lib,self.sample())
        self.assertAlmostEqual(summary['cells'][0]['score'],direct.combined_score,places=4)
    def test_bol_not_flagged(self):
        r=replay(self.lib,self.sample('47761',100));self.assertEqual(r.status,3)
    def test_no_soh_extrapolation(self):
        r=replay(self.lib,self.sample('46931',79.85));self.assertEqual(r.status,6);self.assertEqual(r.trigger_mask,0)
    def test_bad_pair_is_rejected(self):
        s=next(s for s in self.spectra if s['batch']=='测试数据3' and s['cell']=='48421' and s['stage']=='before')
        self.assertEqual(replay(self.lib,s).status,7)
    def test_same_result_above_afe_band_excluded(self):
        s=self.sample('46701',91.05);p,_=wire.prepare_points(s['points']);a=replay(self.lib,s);b=replay(self.lib,{**s,'points':p})
        self.assertEqual(a.status,b.status);self.assertAlmostEqual(a.combined_score,b.combined_score,places=4)
    def test_reject_duplicate_and_truncated_spectra(self):
        s=self.sample();p,_=wire.prepare_points(s['points'])
        for points in (p+p[:1],p[:8]):self.assertEqual(replay(self.lib,{**s,'points':points}).status,7)
    def test_busy_append_order_and_timeout(self):
        self.lib.test_busy(1)
        with self.assertRaisesRegex(RuntimeError,'正在测量'):self.send(1)
        self.lib.test_busy(0);self.send(1)
        with self.assertRaisesRegex(RuntimeError,'顺序'):self.send(2,[[1000,.02,.001]],offset=3)
        self.lib.test_tick(3001)
        s=wire.decode_summary(self.raw('test_summary',232));self.assertEqual(s['cells'][0]['status'],8)
    def test_clear_cancels_replay(self):
        self.send(1);self.send(4);self.lib.test_tick(150)
        self.assertEqual(wire.decode_summary(self.raw('test_summary',232))['cells'][0]['status'],8)
    def test_live_default_cell_and_soh_gates(self):
        # Actual production default must not compare an unqualified 13S4P pack
        # with the single-cell training set just because a scan is complete.
        points,_=wire.prepare_points(self.sample()['points']);points=points[:32]
        # A fixed log grid matching core coverage, linearly resampled for test.
        import numpy as np
        original=np.array(self.sample()['points']);f=np.geomspace(.1,1000,25)
        p=(Point*25)(*(Point(float(x),float(np.interp(np.log(x),np.log(original[:,0]),original[:,1])),float(np.interp(np.log(x),np.log(original[:,0]),original[:,2]))) for x in f))
        self.lib.test_live(p,25);self.lib.test_tick(1000)
        s=wire.decode_summary(self.raw('test_summary',232));self.assertFalse(s['replay']);self.assertEqual(s['cells'][0]['status'],5)
        self.assertIn('SOH尚未标定',s['cells'][0]['reasons'])
    def test_csv_import_is_unit_preserving(self):
        p,_=wire.prepare_points(self.sample()['points'])
        data='hz,real,imag\n'+'\n'.join(','.join(map(str,v)) for v in p)
        parsed=wire.parse_import('sample.csv',base64.b64encode(data.encode()).decode())
        self.assertEqual(parsed['points'],p)

if __name__=='__main__':unittest.main()
