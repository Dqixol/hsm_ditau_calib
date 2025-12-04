print("Warming up...")
import ROOT
ROOT.EnableImplicitMT(16)
ROOT.gROOT.SetBatch()

ROOT.xAOD.Init()
ROOT.xAOD.JetContainer()
ROOT.xAOD.TauJetContainer()
ROOT.xAOD.MuonContainer()
ROOT.xAOD.ElectronContainer()
ROOT.xAOD.EventInfo()
ROOT.xAOD.VertexContainer()
ROOT.gInterpreter.Declare('#include "ntuplerLib.h"')

from xAODDataSource import Helpers
print("Done setting up libraries")

# crossSection_fb = 2337.1e3 
# genFiltEff = 0.8441393
# kFactor = 1.0
# luminosity = 1.0 # fb-1


import glob
directories = {
        "mc23_m1000" : "/data/atlas/users/dongq/scrach/mc23_13p6TeV.526114.MGPy8EG_A14N23LO_RS_G_hh_4tau_AW_c10_M1000.deriv.DAOD_PHYS.e8585_s4360_r15626_p6491/*.root.1",
        "mc23_m1500" : "/data/atlas/users/dongq/scrach/mc23_13p6TeV.526115.MGPy8EG_A14N23LO_RS_G_hh_4tau_AW_c10_M1500.deriv.DAOD_PHYS.e8585_s4360_r15626_p6491/*.root.1",
        "mc23_m2000" : "/data/atlas/users/dongq/scrach/mc23_13p6TeV.526116.MGPy8EG_A14N23LO_RS_G_hh_4tau_AW_c10_M2000.deriv.DAOD_PHYS.e8585_s4360_r15626_p6491/*.root.1",
        "mc20_m1000" : "/data/atlas/users/dongq/scrach/mc20_13TeV.526114.MGPy8EG_A14N23LO_RS_G_hh_4tau_AW_c10_M1000.deriv.DAOD_PHYS.e8582_e8455_s3797_r13144_r13146_p6697/*.root.1",
        "mc20_m1500" : "/data/atlas/users/dongq/scrach/mc20_13TeV.526115.MGPy8EG_A14N23LO_RS_G_hh_4tau_AW_c10_M1500.deriv.DAOD_PHYS.e8582_e8455_s3797_r13144_r13146_p6697/*.root.1",
        "mc20_m2000" : "/data/atlas/users/dongq/scrach/mc20_13TeV.526116.MGPy8EG_A14N23LO_RS_G_hh_4tau_AW_c10_M2000.deriv.DAOD_PHYS.e8582_e8455_s3797_r13144_r13146_p6697/*.root.1",
}

files = {k: glob.glob(v) for k, v in directories.items()}

# cata= 'mc23_m1000'
# cata= 'mc23_m1500'
# cata= 'mc23_m2000'
# cata= 'mc20_m1000'
# cata= 'mc20_m1500'
cata= 'mc20_m2000'

df = Helpers.MakexAODDataFrame(files[cata])

col_to_write = [
    'truth_h_p4',
    'truth_h_p4_vis',
    'truth_dR_tautau',
    'truth_lead_tau_p4',
    'truth_subl_tau_p4',
    'truth_lead_tau_vis_p4',
    'truth_subl_tau_vis_p4',
    'truth_lead_tau_np',
    'truth_subl_tau_np',
    'truth_mu',
    'weight_mc',
    'is_truth_matched_ditau',
    'truth_matched_ditau_p4',
    'truth_matched_vecSum_p4',
    'truth_matched_lead_tau_p4',
    'truth_matched_subl_tau_p4',
    'truth_matched_lead_ntrk',
    'truth_matched_subl_ntrk',
    'truth_matched_lead_q',
    'truth_matched_subl_q',
    'truth_matched_ditau_ntracks',
]

df = df .Define('truthTauPairs', 'findDAODTruthHttHadPair(TruthTausWithDecayVertices)')\
        .Filter('truthTauPairs.size() > 0', 'truth had-had tau pair found')\
        .Define('truthTauPair', 'truthTauPairs[0]')\
        .Define('truth_h_p4', 'truthTauPair.getP4Truth()')\
        .Define('truth_h_p4_vis', 'truthTauPair.getP4TruthVis()')\
        .Define('truth_dR_tautau', 'truthTauPair.getDRTruthVis()')\
        .Define('truth_tau0', 'truthTauPair.tau_h0_info.tau')\
        .Define('truth_tau1', 'truthTauPair.tau_h1_info.tau')\
        .Define('truth_lead_tau_p4', 'truth_tau0->p4()')\
        .Define('truth_subl_tau_p4', 'truth_tau1->p4()')\
        .Define('truth_lead_tau_vis_p4', 'truthTauPair.tau_h0_info.p4TruthVis')\
        .Define('truth_subl_tau_vis_p4', 'truthTauPair.tau_h1_info.p4TruthVis')\
        .Define('truth_lead_tau_np', 'getTauTruthNP(truthTauPair.tau_h0_info)')\
        .Define('truth_subl_tau_np', 'getTauTruthNP(truthTauPair.tau_h1_info)')\
        .Define('truth_lead_tau_q', 'truth_tau0->charge()')\
        .Define('truth_subl_tau_q', 'truth_tau1->charge()')\
        .Define('truth_mu', 'EventInfo.actualInteractionsPerCrossing()')\
        .Define('weight_mc', 'EventInfo.mcEventWeight()')\

df = df .Define('truth_matched_ditau', 'getMatchedDitau(truthTauPair, DiTauJets)')\
        .Define('is_truth_matched_ditau', 'bool(truth_matched_ditau)')\
        .Define('truth_matched_ditau_p4', 'is_truth_matched_ditau ? truth_matched_ditau->p4() : TLorentzVector()')\
        .Define('truth_matched_vecSum_p4', 'is_truth_matched_ditau ? getVecSumP4(truth_matched_ditau) : TLorentzVector()')\
        .Define('truth_matched_lead_tau_p4', 'is_truth_matched_ditau ? getLeadP4(truth_matched_ditau) : TLorentzVector()')\
        .Define('truth_matched_subl_tau_p4', 'is_truth_matched_ditau ? getSublP4(truth_matched_ditau) : TLorentzVector()')\
        .Define('truth_matched_ditau_ntrks_and_charges', 'is_truth_matched_ditau ? getSubjetsNTracksAndCharges(truth_matched_ditau) : std::make_tuple<int, int, float, float>(-1, -1, -1.0, -1.0)')\
        .Define('truth_matched_lead_ntrk', 'std::get<0>(truth_matched_ditau_ntrks_and_charges)')\
        .Define('truth_matched_subl_ntrk', 'std::get<1>(truth_matched_ditau_ntrks_and_charges)')\
        .Define('truth_matched_lead_q', 'std::get<2>(truth_matched_ditau_ntrks_and_charges)')\
        .Define('truth_matched_subl_q', 'std::get<3>(truth_matched_ditau_ntrks_and_charges)')\
        .Define('truth_matched_ditau_ntracks', 'is_truth_matched_ditau ? getDiTauNTracks(truth_matched_ditau) : -1')

print(f"processing {cata}...")
df.Snapshot("ditau", f"tree_{cata}.root", col_to_write)
df.Report().Print()
