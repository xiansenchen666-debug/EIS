"""Actual three-frequency C algorithm, Flash values and MCU service regressions."""
import ctypes as ct
import json
from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'LithiumPlating'));sys.path.append(str(ROOT.parent/'tools'))
from native_build import build,SSP
from validate_multifrequency import Point,Context,Result,Work,History,bind,run
import plating_protocol as wire

STUBS=r'''
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "SSP_LITHIUM_PLATING_SERVICE.h"
static unsigned test_calibrated;
#define DR19_LP_BASELINE_CELL_MATCH test_calibrated
#define DR19_LP_REST_MS 1800000u
#define DR19_LP_REST_CURRENT_MA 30.0f
typedef struct {float frequency_hz,real,imag,magnitude,phase;} tSSPEisResult_t;
static struct {struct {int8_t t_min;} FeatTemp;struct {uint8_t soc,soh,reserved;} FeatSOC;} gDataCenter;
static uint32_t tick;
static bool busy;
static LP_Point buffer[96];
static uint8_t live_count, live_channels = 6u;
static LP_Point live_buffer[13][32];
static uint32_t sys_gettick(void){return tick;}
static bool SSP_EIS_IsMeasuringExclusive(void){return busy;}
static bool SSP_EIS_IsBqReady(void){return true;}
static bool DataCenter_IsCurrentSampleFreshValid(void){return true;}
static bool bq_temp_valid;
static int16_t bq_temp_deci;
static bool DataCenter_IsBqCellTempSampleFreshValid(void){return bq_temp_valid;}
static int16_t DataCenter_GetBqCellTempDeciC(void){return bq_temp_deci;}
static int32_t DataCenter_GetBqProtectionCurrentMa(void){return 0;}
static uint8_t SSP_EIS_GetCellCount(void){return live_channels;}
static uint8_t SSP_EIS_GetSweepPointCount(void){return live_count;}
static bool SSP_EIS_GetSweepResult(uint8_t i,uint16_t ch,tSSPEisResult_t *o){
    if(i>=live_count)return false;o->frequency_hz=live_buffer[ch][i].hz;o->real=live_buffer[ch][i].real;o->imag=live_buffer[ch][i].imag;return true;
}
static bool SSP_EIS_ReplayBegin(void){return !busy;}
static LP_Point *SSP_EIS_ReplayBuffer(void){return buffer;}
'''
WRAPPER=r'''
void test_reset(void){tick=0;busy=false;live_channels=6u;test_calibrated=1;bq_temp_valid=true;bq_temp_deci=250;gDataCenter.FeatTemp.t_min=-99;gDataCenter.FeatSOC.soc=50;gDataCenter.FeatSOC.soh=90;gDataCenter.FeatSOC.reserved=0;SSP_LP_Init();}
void test_allow_live(void){test_calibrated=1;}
void test_disable_baseline(void){test_calibrated=0;}
void test_context_inputs(int temp_valid,int temp_deci,unsigned soh,unsigned soc){bq_temp_valid=(temp_valid!=0);bq_temp_deci=(int16_t)temp_deci;gDataCenter.FeatSOC.soh=(uint8_t)soh;gDataCenter.FeatSOC.soc=(uint8_t)soc;}
void test_write(const unsigned char *p){memcpy(&gLP_ReplayRequest,p,sizeof(gLP_ReplayRequest));SSP_LP_ReplayWritten();}
void test_ack(unsigned char *p){memcpy(p,&gLP_ReplayAck,sizeof(gLP_ReplayAck));}
void test_summary(unsigned char *p){memcpy(p,&gLP_CudSummary,sizeof(gLP_CudSummary));}
void test_detail(unsigned char *p){memcpy(p,&gLP_CudDetails[0],sizeof(LP_CudDetail));}
/* Native-test access only: internal evidence is never a CUD register. */
void test_result(LP_Result *p){*p=sResult;}
void test_tick(unsigned n){unsigned i;for(i=0;i<n;i++){tick+=10;SSP_LP_Process();}}
void test_busy(int value){busy=(value!=0);}
void test_live_collect(const LP_Point *p,unsigned n){
    unsigned ch,i;live_count=(uint8_t)n;
    for(ch=0;ch<live_channels;ch++)memcpy(live_buffer[ch],p,n*sizeof(LP_Point));
    SSP_LP_BeginScan();
    for(ch=0;ch<live_channels;ch++)for(i=0;i<n;i++)SSP_LP_RecordPoint((uint8_t)ch,p[i].hz,p[i].real,p[i].imag);
}
void test_peer_scan(const LP_Point *p,unsigned channels,unsigned n){
    unsigned ch,i;live_channels=(uint8_t)channels;live_count=(uint8_t)n;
    for(ch=0;ch<channels;ch++)memcpy(live_buffer[ch],p+ch*n,n*sizeof(LP_Point));
    SSP_LP_BeginScan();
    for(ch=0;ch<channels;ch++)for(i=0;i<n;i++)SSP_LP_RecordPoint((uint8_t)ch,p[ch*n+i].hz,p[ch*n+i].real,p[ch*n+i].imag);
    SSP_LP_EndScan();
}
void test_append_points(const LP_Point *p,unsigned channels){
    unsigned ch;
    for(ch=0;ch<channels;ch++)SSP_LP_RecordPoint((uint8_t)ch,p[ch].hz,p[ch].real,p[ch].imag);
    SSP_LP_EndScan();
}
void test_finish(void){SSP_LP_EndScan();}
void test_live(const LP_Point *p,unsigned n){test_live_collect(p,n);test_finish();}
void test_model_sizes(unsigned *p){p[0]=sizeof(LP_Result);p[1]=sizeof(LP_Work);p[2]=sizeof(LP_History);}
unsigned test_sizes(void){return sizeof(LP_CudSummary)==127u && sizeof(LP_CudCell)==9u && sizeof(LP_ReplayRequest)==64u && sizeof(LP_ReplayAck)==12u;}
'''


class MultiFrequencyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(prefix='multi_service_test_');folder=Path(cls.tmp.name)
        source=(SSP/'SSP_LITHIUM_PLATING_SERVICE.c').read_text(encoding='utf8')
        source=re.sub(r'^#include[^\r\n]*','',source,flags=re.M)
        testc=folder/'harness.c'
        testc.write_text(STUBS+source+'\n#include "SSP_PLATING_Z1.c"\n'+WRAPPER,encoding='utf8')
        cls.lib=bind(ct.CDLL(str(build(folder,testc,['test_reset','test_write','test_ack','test_summary','test_result',
            'test_live_collect','test_finish','test_detail','test_tick','test_busy','test_live','test_sizes','test_model_sizes','test_allow_live','test_disable_baseline','test_context_inputs','test_peer_scan','test_append_points']))))
        cls.samples=json.loads((ROOT/'LithiumPlating/results_fourfreq/sustech_validation_input.json').read_text('utf-8'))
        cls.inventory=json.loads((ROOT/'LithiumPlating/results_fourfreq/raw_inventory.json').read_text('utf-8'))
        cls.baseline=json.loads((ROOT/'LithiumPlating/results_fourfreq/baseline.json').read_text('utf-8'))
    @classmethod
    def tearDownClass(cls):
        import _ctypes
        _ctypes.FreeLibrary(cls.lib._handle);del cls.lib;cls.tmp.cleanup()
    def setUp(self):self.lib.test_reset()
    def raw(self,name,n):
        out=(ct.c_ubyte*n)();getattr(self.lib,name)(out);return bytes(out)
    def send(self,op,points=(),offset=0,soh=90.48,key=48061,token=1):
        p=wire.replay_packet(op,points,offset,25,50,soh,key,token)
        self.lib.test_write((ct.c_ubyte*len(p)).from_buffer_copy(p))
        return wire.decode_ack(self.raw('test_ack',12),op)
    def sample(self,cell='48061',soh=90.48):
        return next(s for s in self.samples if s['stage']=='followup' and s['cell']==cell and s['soh']==soh)
    def upload(self,s,reference=False,reset=False,key=48061,token=1):
        p,_=wire.prepare_points(s['points'])
        self.send(1,offset=1|(2 if reference else 0)|(4 if reset else 0),soh=s['soh'],key=key,token=token)
        for off in range(0,len(p),4):self.send(2,p[off:off+4],off,soh=s['soh'])
        self.send(3,soh=s['soh']);self.lib.test_tick(100)
        return Result.from_buffer_copy(self.raw('test_result',ct.sizeof(Result))),wire.decode_summary(self.raw('test_summary',wire.SUMMARY_LENGTH))
    def model(self,soh=90,T=25,soc=50):
        arrays=[(ct.c_float*8)() for _ in range(4)]
        self.assertEqual(self.lib.LP_GetBaseline(T,soc,soh,*arrays),1)
        return [list(v) for v in arrays]
    def synthetic(self,soh=90,values=None):
        if values is None:values=self.model(soh)[0]
        return dict(T=25,soc=50,soh=soh,points=[[f,values[i]/1000,values[i+4]/1000] for i,f in enumerate([1,10,100,1000])])
    def test_live_waits_for_scan_completion(self):
        self.lib.test_allow_live()
        sample = self.synthetic()
        points = (Point*4)(*(Point(*v) for v in sample['points']))
        self.lib.test_live_collect(points, 4)
        self.lib.test_tick(100)
        summary = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
        self.assertTrue(all(c['grade'] is None for c in summary['cells']))
        self.lib.test_finish()
        self.lib.test_tick(100)
        summary = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
        self.assertTrue(all(c['grade'] == 0 for c in summary['cells']))

    def test_interpolation_matches_independent_raw_node_weights(self):
        import random
        rng = random.Random(303)
        nodes = {(n['T'],n['soc'],n['soh']):n for n in self.baseline['nodes']}
        for _ in range(80):
            t0 = rng.choice([15,25,35]); s0,s1 = rng.choice([(10,50),(50,100)])
            h0 = rng.choice([80,85,90])
            wt,ws,wh = [rng.random() for _ in range(3)]
            t,soc,soh = t0+10*wt,s0+(s1-s0)*ws,h0+5*wh
            actual = self.model(soh,T=t,soc=soc)
            for index,key in enumerate(['center','low','high']):
                expected = [0.0]*8
                for it,tw in enumerate([1-wt,wt]):
                    for js,sw in enumerate([1-ws,ws]):
                        for kh,hw in enumerate([1-wh,wh]):
                            n = nodes[(t0+10*it,[s0,s1][js],h0+5*kh)]
                            for k in range(8):expected[k] += tw*sw*hw*n[key][k]
                for got,want in zip(actual[index],expected):self.assertAlmostEqual(got,want,delta=3e-5)
            noise = [0.0]*8
            for it,tw in enumerate([1-wt,wt]):
                for js,sw in enumerate([1-ws,ws]):
                    corner = self.model(h0,T=t0+10*it,soc=[s0,s1][js])[3]
                    for k in range(8):noise[k] += tw*sw*corner[k]
            for got,want in zip(actual[3],noise):self.assertAlmostEqual(got,want,delta=2e-6)
            for lo,center,hi in zip(actual[1],actual[0],actual[2]):self.assertLessEqual(lo,center);self.assertLessEqual(center,hi)

    def test_interpolation_grades_continuity_and_unsupported_edges(self):
        mu,lo,hi,noise = self.model(92.5,T=30,soc=70)
        for count in range(4):
            values = mu[:]
            for i in range(count):values[i]=hi[i]+noise[i]+1
            sample = self.synthetic(92.5,values);sample.update(T=30,soc=70)
            r,_=run(self.lib,sample)
            self.assertEqual(r.score,count);self.assertEqual(r.frequency_mask,(1<<count)-1)
        for axis,center in [('T',25),('soc',50),('soh',90)]:
            kw=dict(T=25,soc=50,soh=90)
            kw[axis]=center-0.001;a=self.model(**kw)
            kw[axis]=center+0.001;b=self.model(**kw)
            for left,right in zip(a,b):
                for x,y in zip(left,right):self.assertLess(abs(x-y),0.03)
        for t,soc,soh in [(14.9,50,90),(45.1,50,90),(25,9.9,90),(25,100.1,90),(25,50,79.9),(25,50,100.1),(15,50,100),(25,10,100),(20,50,98)]:
            arrays=[(ct.c_float*8)() for _ in range(4)]
            self.assertEqual(self.lib.LP_GetBaseline(t,soc,soh,*arrays),0,(t,soc,soh))

    def test_three_frequency_grades_and_detail_round_trip(self):
        mu, lo, hi, noise = self.model()
        for count in range(4):
            values = mu[:]
            for k in range(count):
                values[k] = hi[k] + noise[k] + 1
                values[k+4] = hi[k+4] + noise[k+4] + 1
            values[3] = hi[3] + 100
            values[7] = hi[7] + 100
            sample = self.synthetic(values=values)
            sample['points'] = sample['points'][:3]
            result, summary = self.upload(sample, reset=True, token=count+10)
            cell = summary['cells'][0]
            self.assertEqual(cell['grade'], count)
            self.assertEqual(result.frequency_mask, (1 << count)-1)
            detail = wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), cell)
            self.assertEqual(sum(p['abnormal'] for p in detail['points']), count)
            for index, point in enumerate(detail['points']):
                self.assertAlmostEqual(point['real_pct'], result.deviation_pct[index], places=4)
                self.assertAlmostEqual(point['imag_delta_mohm'], result.residual[index+4], places=4)
        self.send(4)
        cell = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))['cells'][0]
        detail = wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), cell)
        self.assertIsNone(cell['grade'])
        self.assertEqual(detail['available_mask'], 0)
        self.assertTrue(all(not p['available'] for p in detail['points']))

    def test_wire_and_ctypes_sizes(self):
        self.assertEqual(self.lib.test_sizes(),1)
        sizes=(ct.c_uint*3)();self.lib.test_model_sizes(sizes)
        self.assertEqual(list(sizes),[ct.sizeof(Result),ct.sizeof(Work),ct.sizeof(History)])
    def test_all_eight_flash_features_preserve_binary64(self):
        self.assertEqual(self.lib.LP_RawCount(),223)
        count=0
        for s in self.inventory:
            for i,v in enumerate(s['values_mohm']):
                actual=ct.c_double()
                self.assertEqual(self.lib.LP_RawFeatureAt(s['index'],i,ct.byref(actual)),1)
                self.assertEqual(struct.pack('<d',actual.value),struct.pack('<d',v));count+=1
        self.assertEqual(count,1784)
        self.assertEqual(self.lib.LP_RawFeatureAt(223,0,ct.byref(actual)),0)
    def test_every_supported_baseline_node_matches_source_statistics(self):
        for node in self.baseline['nodes']:
            arrays=[(ct.c_float*8)() for _ in range(4)]
            ok=self.lib.LP_GetBaseline(node['T'],node['soc'],node['soh'],*arrays)
            self.assertEqual(ok,int(node['n_cells']>=2))
            if ok:
                for a,name in zip(arrays,['center','low','high']):
                    for actual,expected in zip(a,node[name]):self.assertAlmostEqual(actual,expected,delta=1e-5)
    def test_three_frequency_extraction_and_medians(self):
        from generate_multifrequency_reference import features
        source=json.loads((ROOT/'LithiumPlating/data/sysu_spectra.json').read_text('utf-8'))
        for s in source:
            if s['soh'] is None:continue
            actual,_=run(self.lib,s);expected=features(s['points'])
            for k in (0,1,2,4,5,6):self.assertAlmostEqual(actual.value[k],expected[k],delta=1e-4)
    def test_actual_c_service_round_trip(self):
        before=self.sample();after=self.sample(soh=84.87)
        _,a=self.upload(before,reference=True,reset=True)
        self.assertTrue(a['cells'][0]['suspected'])
        d,b=self.upload(after,token=2)
        self.assertTrue(b['cells'][0]['suspected']);self.assertEqual(b['model_version'],0x0303)
        self.assertEqual(b['cells'][0]['cell_number'],48061)
        h=History();run(self.lib,before,h,1,1);v,_=run(self.lib,after,h,0,2)
        self.assertAlmostEqual(b['cells'][0]['degree'],v.score,places=4)
        self.assertEqual(d.feature_mask,v.feature_mask)
        self.assertEqual(d.frequency_mask,7)  # Absolute deviation at all four frequencies.
    def test_1000hz_only_followup_is_clear_under_three_frequency_policy(self):
        for token,sample in enumerate([s for s in self.samples if s['stage']=='followup' and s['cell']=='47761'],1):
            d,s=self.upload(sample,key=47761,token=token)
        self.assertEqual(d.status,3);self.assertFalse(s['cells'][0]['suspected'])
    def test_first_measurement_and_another_cell_classify_without_reference(self):
        d,s=self.upload(self.sample(soh=84.87))
        self.assertTrue(s['cells'][0]['suspected']);self.assertFalse(d.reasons&1024)
        self.assertTrue(d.flags&32);self.assertFalse(d.flags&16)
        self.upload(self.sample(),True,True)
        _,s=self.upload(self.sample(soh=84.87),key=47001,token=2)
        self.assertTrue(s['cells'][0]['suspected'])
    def test_same_token_does_not_count_as_repeat(self):
        self.upload(self.sample(),True,True)
        d,_=self.upload(self.sample(),True)
        self.assertEqual(d.current_count,1);self.assertTrue(d.flags&8)
        self.assertEqual(d.reference_count,0)
    def test_missing_frequencies_and_nonfinite_imaginary_are_rejected(self):
        s=self.synthetic()
        for points in [s['points'][:1],s['points'][:2],[[f,r,float('nan')] for f,r,i in s['points']]]:
            self.assertEqual(run(self.lib,{**s,'points':points})[0].status,7)
        with self.assertRaisesRegex(ValueError,'非有限'):wire.prepare_points([[1,.03,float('nan')]])
    def test_same_frequency_real_and_imaginary_count_as_one(self):
        mu,lo,hi,noise=self.model();changed=mu[:]
        for k in [2,6]:changed[k]-=1.5*(hi[k]-lo[k]+noise[k])
        h=History();run(self.lib,self.synthetic(),h,1,1)
        v,_=run(self.lib,self.synthetic(values=changed),h,0,2)
        self.assertEqual(v.status,10);self.assertEqual(v.frequency_mask,4)
        self.assertEqual(v.feature_mask,(1<<2)|(1<<6))
    def test_two_frequencies_trigger_and_normal_growth_does_not(self):
        h=History();run(self.lib,self.synthetic(100),h,1,1)
        r,_=run(self.lib,self.synthetic(80),h,0,2)
        self.assertEqual(r.status,3)
        self.assertLess(max(abs(x) for x in r.residual),1e-4)
        mu,lo,hi,noise=self.model();changed=mu[:]
        for k in [5,6]:changed[k]-=1.5*(hi[k]-lo[k]+noise[k])
        h=History();run(self.lib,self.synthetic(),h,1,1)
        r,_=run(self.lib,self.synthetic(values=changed),h,0,2)
        self.assertEqual(r.status,4);self.assertGreater(r.score,1)
    def test_previous_measurement_does_not_cancel_absolute_offset(self):
        offset=[2,1,3,.5,-.2,.3,-.1,.2]
        a=[x+d for x,d in zip(self.model(100)[0],offset)]
        b=[x+d for x,d in zip(self.model(80)[0],offset)]
        h=History();run(self.lib,self.synthetic(100,a),h,1,1)
        r,_=run(self.lib,self.synthetic(80,b),h,0,2)
        for k in (0,1,2,4,5,6):self.assertAlmostEqual(r.residual[k],offset[k],delta=1e-4)
        fresh,_=run(self.lib,self.synthetic(80,b))
        self.assertEqual(r.status,fresh.status);self.assertAlmostEqual(r.score,fresh.score)
        self.assertEqual(list(r.actual_delta),[0]*8);self.assertEqual(list(r.expected_delta),[0]*8)
    def test_absolute_envelope_and_noise_do_not_shrink_with_repeat_count(self):
        mu,lo,hi,noise=self.model();s=self.synthetic();h=History()
        run(self.lib,s,h,1,1);a,_=run(self.lib,s,h,0,2)
        h=History()
        for token in range(1,4):run(self.lib,s,h,1,token)
        for token in range(4,7):b,_=run(self.lib,s,h,0,token)
        for k in (0,1,2,4,5,6):
            for result in (a,b):
                population=mu[k]-lo[k] if result.residual[k]<0 else hi[k]-mu[k]
                self.assertAlmostEqual(result.tolerance[k],population+noise[k],delta=1e-5)
    def test_range_context_and_missing_soh_gates(self):
        self.assertEqual(run(self.lib,self.sample('46931',79.85))[0].status,6)
        for change in [{'T':14},{'soc':9},{'soh':101}]:
            self.assertEqual(run(self.lib,{**self.synthetic(),**change})[0].status,6)
        s=self.synthetic();s['soh']=None
        r,_=run(self.lib,s);self.assertEqual(r.status,5);self.assertTrue(r.reasons&4)
        h=History();run(self.lib,self.sample(),h,1,1)
        r,_=run(self.lib,{**self.sample(soh=84.87),'T':26.5},h,0,2)
        self.assertIn(r.status,(3,4,10))  # Interior temperature uses an interpolated baseline.
        self.assertEqual(r.current_count,1)
    def test_busy_order_timeout_cancel(self):
        self.lib.test_busy(1)
        with self.assertRaisesRegex(RuntimeError,'正在测量'):self.send(1)
        self.lib.test_busy(0);self.send(1)
        with self.assertRaisesRegex(RuntimeError,'顺序'):self.send(2,[[1,.03,0]],offset=3)
        self.lib.test_tick(3001)
        self.assertIsNone(wire.decode_summary(self.raw('test_summary',wire.SUMMARY_LENGTH))['cells'][0]['suspected'])
        self.send(1);self.send(4)
        self.assertIsNone(wire.decode_summary(self.raw('test_summary',wire.SUMMARY_LENGTH))['cells'][0]['suspected'])
    def test_computing_replay_cannot_be_overwritten(self):
        self.send(1,offset=3);self.send(2,self.synthetic()['points'],offset=0);self.send(3)
        with self.assertRaisesRegex(RuntimeError,'回放计算'):self.send(1,offset=3,key=47001)
        self.lib.test_tick(100)
        d=Result.from_buffer_copy(self.raw('test_result',ct.sizeof(Result)))
        self.assertEqual(d.current_count,1)
        self.assertEqual(wire.decode_summary(self.raw('test_summary',wire.SUMMARY_LENGTH))['cells'][0]['cell_number'],48061)

    def test_peer_scan_separates_observed_channels_and_resets_reference(self):
        # mOhm from the captured 13-channel sweep at 1, 10 and 100 Hz.
        real1 = [35.340, 35.870, 36.490, 36.541, 29.769, 35.067, 33.010,
                 35.604, 35.425, 31.104, 35.573, 31.287, 35.796]
        real10 = [34.065, 34.272, 34.745, 34.831, 28.460, 33.569, 30.867,
                  34.251, 33.993, 29.409, 34.102, 29.932, 34.298]
        imag100 = [-7.590, -7.236, -7.550, -7.421, -5.545, -7.034, -5.656,
                   -7.267, -7.226, -5.395, -7.291, -5.751, -7.525]
        spectra = [[Point(1, a/1000, -.0002), Point(10, b/1000, -.0015),
                    Point(100, .023, c/1000)] for a,b,c in zip(real1, real10, imag100)]
        self.lib.test_disable_baseline()
        self.lib.test_context_inputs(0, 900, 101, 101)
        def scan(spectra):
            points = (Point*(len(spectra)*3))(*(p for spectrum in spectra for p in spectrum))
            self.lib.test_peer_scan(points, len(spectra), 3)
            self.lib.test_tick(100)
            return wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
        summary = scan(spectra)
        self.assertEqual(summary['model_version'], wire.PEER_MODEL_VERSION)
        self.assertTrue(summary['peer_comparison'])
        self.assertEqual([c['cell_number'] for c in summary['cells'] if c['grade'] == 3],
                         [5, 7, 10, 12])
        self.assertEqual(sum(c['grade'] == 0 for c in summary['cells']), 9)

        # A new uniform scan does not use the previous batch as its baseline.
        summary = scan([spectra[0]] * 13)
        self.assertTrue(all(c['grade'] == 0 for c in summary['cells']))

        # Missing one target no longer discards other usable targets.
        bad = [Point(1, .03, -.001), Point(10, .03, -.001), Point(10, .03, -.001)]
        summary = scan([spectra[0]] * 4 + [bad] * 9)
        self.assertTrue(all(c['grade'] is not None for c in summary['cells']))
        detail = wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), summary['cells'][0])
        self.assertEqual(detail['evaluated_mask'], 3)
        self.assertEqual(detail['available_mask'], 7)
        self.assertEqual(detail['rct']['state'], 1)

    def test_partial_single_nearby_and_rct_without_full_spectrum(self):
        def scan(spectra):
            n = len(spectra[0])
            points = (Point*(len(spectra)*n))(*(p for spectrum in spectra for p in spectrum))
            self.lib.test_peer_scan(points, len(spectra), n)
            self.lib.test_tick(100)
            summary = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
            return summary, wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), summary['cells'][0])
        for hz, mask in ((1, 1), (9.8, 2), (98, 4)):
            summary, detail = scan([[Point(hz, .03, -.001)]] * 13)
            self.assertTrue(all(c['grade'] == 0 for c in summary['cells']))
            self.assertEqual(detail['evaluated_mask'], mask)
            self.assertEqual(detail['evaluated_count'], 1)
            self.assertEqual(detail['rct']['state'], 0)
            self.assertEqual(next(p for p in detail['points'] if p['available'])['actual_hz'], hz)
        # A valid unrelated measurement is not a bad spectrum or a fabricated target.
        summary, detail = scan([[Point(3500, .03, -.001)]] * 13)
        self.assertEqual(detail['reasons'], 4096)
        self.assertEqual(detail['available_mask'], 0)
        self.assertEqual(summary['cells'][0]['status'], 0)
        # Two endpoints suffice: no 10-Hz point or full sweep required.
        normal = [Point(.98, .03, -.001), Point(98, .02, -.002)]
        outlier = [Point(.98, .025, -.001), Point(98, .02, -.002)]
        summary, detail = scan([outlier] + [normal] * 12)
        self.assertEqual(detail['evaluated_mask'], 5)
        self.assertAlmostEqual(detail['rct']['value_mohm'], 5, places=4)
        self.assertAlmostEqual(detail['rct']['reference_mohm'], 10, places=4)
        self.assertAlmostEqual(detail['rct']['delta_mohm'], -5, places=4)
        self.assertEqual(detail['rct']['state'], 3)
        self.assertEqual(summary['cells'][0]['grade'], 2)  # One frequency plus Rct.
        self.assertEqual(detail['evaluated_item_count'], 3)
        # A fresh single-point run must not reuse an old Rct endpoint.
        _, detail = scan([[Point(10, .03, -.001)]] * 13)
        self.assertIsNone(detail['rct']['value_mohm'])
        self.assertEqual(detail['available_mask'], 2)
        # Bad 100-Hz input does not discard the valid 1-Hz feature.
        _, detail = scan([[Point(1, .03, -.001), Point(100, float('nan'), -.001)]] * 13)
        self.assertEqual(detail['evaluated_mask'], 1)
        # Rct remains signed, not magnitude subtraction or absolute value.
        _, detail = scan([[Point(1, .02, -.001), Point(100, .03, -.002)]] * 13)
        self.assertAlmostEqual(detail['rct']['value_mohm'], -10, places=4)
        self.assertEqual(detail['rct']['state'], 2)

    def test_rct_vote_alone_and_four_item_grade(self):
        normal = [Point(1, .03, -.001), Point(10, .025, -.002), Point(100, .02, -.003)]
        def scan(candidate):
            spectra = [candidate] + [normal] * 12
            points = (Point*39)(*(p for spectrum in spectra for p in spectrum))
            self.lib.test_peer_scan(points, 13, 3)
            self.lib.test_tick(100)
            summary = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
            cell = summary['cells'][0]
            detail = wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), cell)
            return cell, detail
        # Endpoint residuals of +/-0.4 mOhm are individually inside 0.5;
        # their difference shifts by -0.8 mOhm, so only Rct votes.
        cell, detail = scan([Point(1, .0296, -.001), normal[1], Point(100, .0204, -.003)])
        self.assertEqual(cell['grade'], 1)
        self.assertEqual(cell['status'], 2)
        self.assertEqual(detail['frequency_mask'], 0)
        self.assertEqual(detail['rct']['state'], 3)
        self.assertEqual(detail['evaluated_item_count'], 4)
        # Only the three downward real residuals vote; imaginary values are ignored.
        # Rct adds exactly one further vote.
        cell, detail = scan([Point(1, .028, -.002), Point(10, .024, -.003), Point(100, .019, -.004)])
        self.assertEqual(cell['grade'], 4)
        self.assertEqual(detail['frequency_mask'], 7)
        self.assertEqual(detail['feature_mask'], 7)
        self.assertEqual(detail['rct']['state'], 3)
        # A new uniform acquisition clears both the Rct vote and summary grade.
        cell, detail = scan(normal)
        self.assertEqual(cell['grade'], 0)
        self.assertEqual(detail['rct']['state'], 2)

    def test_live_downward_only_and_imaginary_independent(self):
        normal = [Point(1, .03, -.001), Point(10, .025, -.002), Point(100, .02, -.003)]
        def scan(candidate, reference=normal):
            spectra = [candidate] + [reference] * 12
            n = len(reference)
            points = (Point*(13*n))(*(p for row in spectra for p in row))
            self.lib.test_peer_scan(points, 13, n)
            self.lib.test_tick(100)
            summary = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
            cell = summary['cells'][0]
            return cell, wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), cell)
        # All real values and Rct rise well above tolerance: zero votes.
        cell, detail = scan([Point(1, .035, .1), Point(10, .027, -.1), Point(100, .021, .1)])
        self.assertEqual(cell['grade'], 0)
        self.assertEqual(detail['rct']['state'], 2)
        self.assertGreater(detail['rct']['delta_mohm'], .5)
        self.assertEqual(detail['feature_mask'], 0)
        # Imaginary-only shifts and missing imaginary values never vote or veto Re.
        for imag in (.1, -.1, float('nan'), float('inf')):
            cell, detail = scan([Point(p.hz, p.real, imag) for p in normal])
            self.assertEqual(cell['grade'], 0)
            self.assertEqual(detail['evaluated_mask'], 7)
            self.assertTrue(all(not p['imag_used'] for p in detail['points']))
            self.assertTrue(all(p['imag_delta_mohm'] == p['imag_threshold_pct'] == 0 for p in detail['points']))
        # Rct rises while Re100 falls: only Re100 counts.
        cell, detail = scan([normal[0], normal[1], Point(100, .018, float('nan'))])
        self.assertEqual(cell['grade'], 1)
        self.assertEqual(detail['frequency_mask'], 4)
        self.assertEqual(detail['rct']['state'], 2)
        # Every target works on its own, including invalid unused imaginary input.
        for hz, mask in ((1, 1), (10, 2), (100, 4)):
            cell, detail = scan([Point(hz, .029, float('nan'))], [Point(hz, .03, -.001)])
            self.assertEqual(cell['grade'], 1)
            self.assertEqual(detail['frequency_mask'], mask)
            self.assertEqual(detail['rct']['state'], 0)
        # Strict boundary: equality and smaller deviations do not count.
        for real, grade in ((.0315, 0), (.0316, 0), (.0314, 1), (.033, 0)):
            cell, detail = scan([Point(1, real, 0)], [Point(1, .032, 0)])
            self.assertEqual(cell['grade'], grade)

    def test_manual_points_update_partial_result_and_rct_in_current_batch(self):
        first = (Point*13)(*[Point(1, .03, -.001) for _ in range(13)])
        self.lib.test_peer_scan(first, 13, 1)
        self.lib.test_tick(100)
        for hz, real, value in ((98, .02, 10), (100, .025, 5), (100, .026, 4)):
            points = (Point*13)(*[Point(hz, real, -.002) for _ in range(13)])
            self.lib.test_append_points(points, 13)
            self.lib.test_tick(100)
            summary = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
            detail = wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), summary['cells'][0])
            self.assertEqual(detail['available_mask'], 5)
            self.assertAlmostEqual(detail['rct']['value_mohm'], value, places=4)
            self.assertEqual(detail['rct']['high_hz'], hz)
        # A farther point cannot silently replace the closest measurement.
        points = (Point*13)(*[Point(90, .02, -.002) for _ in range(13)])
        self.lib.test_append_points(points, 13)
        self.lib.test_tick(100)
        summary = wire.decode_summary(self.raw('test_summary', wire.SUMMARY_LENGTH))
        detail = wire.decode_detail(self.raw('test_detail', wire.DETAIL_LENGTH), summary['cells'][0])
        self.assertEqual(detail['rct']['high_hz'], 100)
        self.assertAlmostEqual(detail['rct']['value_mohm'], 4, places=4)

    def test_both_sides_and_imaginary_closer_to_zero(self):
        mu,lo,hi,noise=self.model()
        for side in (-1,1):
            values=mu[:]
            for k in (4,5):values[k]=(lo[k]-noise[k]-.02) if side<0 else (hi[k]+noise[k]+.02)
            r,_=run(self.lib,self.synthetic(values=values))
            self.assertEqual(r.status,4);self.assertEqual(r.frequency_mask,3)
            self.assertEqual(r.feature_mask,48)
            for k in (4,5):self.assertGreater(r.residual[k]*side,0)
        # Moving just inside both expanded boundaries clears the votes.
        values=mu[:];values[0]=lo[0]-noise[0]+.002;values[5]=hi[5]+noise[5]-.002
        r,_=run(self.lib,self.synthetic(values=values))
        self.assertEqual(r.status,3)

    def test_replay_repeat_limit_reset_and_unidentified_samples(self):
        s=self.synthetic();h=History()
        for token in range(1,5):r,_=run(self.lib,s,h,0,token)
        self.assertEqual(r.current_count,4)
        r,_=run(self.lib,s,h,0,4);self.assertTrue(r.flags&8)
        r,_=run(self.lib,s,h,0,5);self.assertEqual(r.status,5);self.assertTrue(r.reasons&2048)
        r,_=run(self.lib,self.synthetic(95),h,0,6)
        self.assertEqual(r.current_count,1);self.assertEqual(r.status,3)
        for _ in range(6):r,_=run(self.lib,s,h,0,0)
        self.assertEqual(r.current_count,1);self.assertEqual(r.status,3)

    def test_followup_three_frequency_states_match_independent_bounds(self):
        groups={}
        for sample in self.samples:
            if sample['stage']=='followup':groups.setdefault((sample['cell'],sample['soh']),[]).append(sample)
        statuses=[]
        for (cell,soh),samples in groups.items():
            h=History()
            for token,s in enumerate(samples,1):r,_=run(self.lib,s,h,0,token)
            expected=6 if soh<80 else 3 if cell=='47761' else 4
            self.assertEqual(r.status,expected,(cell,soh))
            if expected==4:self.assertEqual(r.frequency_mask,7,(cell,soh))
            if expected!=6:
                mu,lo,hi,noise=self.model(soh)
                # Independent bound comparisons, including every imaginary sign.
                mask=sum(1<<k for k in (0,1,2,4,5,6) if r.value[k]<lo[k]-noise[k] or r.value[k]>hi[k]+noise[k])
                self.assertEqual(r.feature_mask,mask,(cell,soh))
            statuses.append(r.status)
        self.assertEqual((statuses.count(4),statuses.count(3),statuses.count(6)),(18,1,1))

if __name__=='__main__':unittest.main()
