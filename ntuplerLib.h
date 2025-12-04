#pragma once

#ifndef __CLING__
#include <xAOD/TauJetContainer.h>
#include <xAOD/TauJet.h>
#include <xAOD/JetContainer.h>
#include <xAOD/ElectronContainer.h>
#include <xAOD/Electron.h>
#include <xAOD/MuonContainer.h>
#include <xAOD/TruthParticleContainer.h>
#include <xAODTracking/VertexContainer.h>
#include <TLorentzVector.h>
#endif

struct TruthTauInfo {
    const xAOD::TruthParticle* tau;
    bool isHadronic= false;
    bool isMuonic= false;
    bool isElectronic= false;
    bool isTransientDecay = false; 
    std::vector<const xAOD::TruthParticle*> hadrons;
    std::vector<const xAOD::TruthParticle*> hadrons_charged;
    std::vector<const xAOD::TruthParticle*> hadrons_neutral;
    std::vector<const xAOD::TruthParticle*> leptons;
    std::vector<const xAOD::TruthParticle*> neutrinos;
    TLorentzVector p4TruthVis;
    TLorentzVector p4TruthInVis;
    TLorentzVector p4TruthFull() const {
        return tau->p4();
    }
    std::vector<const xAOD::TruthParticle*> getAllDecayProducts() const {
        std::vector<const xAOD::TruthParticle*> all_products;
        all_products.insert(all_products.end(), hadrons.begin(), hadrons.end());
        all_products.insert(all_products.end(), leptons.begin(), leptons.end());
        all_products.insert(all_products.end(), neutrinos.begin(), neutrinos.end());
        return all_products;
    }
};

struct TruthTauPair {
    TruthTauInfo tau_mu_info, tau_e_info, tau_h0_info, tau_h1_info;
    std::pair<TruthTauInfo, TruthTauInfo> taus;
    bool found_ehad = false;
    bool found_muhad = false;
    bool found_hadhad = false;
    TLorentzVector getP4TruthVis() const {
        TLorentzVector p4_vis = taus.first.p4TruthVis + taus.second.p4TruthVis;
        return p4_vis;
    }
    TLorentzVector getP4Truth() const {
        TLorentzVector p4 = taus.first.p4TruthFull() + taus.second.p4TruthFull();
        return p4;
    }
    float getDRTruthVis() const {
        return taus.first.p4TruthVis.DeltaR(taus.second.p4TruthVis);
    }
};

const xAOD::TruthParticle* traceTauDecay(const xAOD::TruthParticle* tp){
    std::vector<const xAOD::TruthParticle*> decay_parts;
    int n_out_tau = 0;
    int n_out_tau_neutrino = 0;
    int index_out_tau = -1;
    for (int i = 0; i < tp->decayVtx()->nOutgoingParticles(); i++){
        auto p = tp->decayVtx()->outgoingParticle(i);
        if (p->absPdgId() == 15){
            n_out_tau++;
            index_out_tau = i;
        }
        if (p->absPdgId() == 16){
            n_out_tau_neutrino++;
        }
    }
    if (n_out_tau > 0){
        assert (n_out_tau == 1);
        return traceTauDecay(tp->decayVtx()->outgoingParticle(index_out_tau));
    }
    if (n_out_tau_neutrino > 0){
        assert(n_out_tau_neutrino == 1);
        return tp;
    }
    assert(1==0);
    return nullptr;
}

void printTruthTauInfo(const TruthTauInfo& tau_info) {
    std::cout << "TruthTauInfo: " << std::endl;
    std::cout << "  pt          : " << tau_info.tau->p4().Pt() / 1e3 << " GeV" << std::endl;
    std::cout << "  ptTruthVis. : " << tau_info.p4TruthVis.Pt() / 1e3 << " GeV" << std::endl;
    std::cout << "  ptTruthInVis: " << tau_info.p4TruthInVis.Pt() / 1e3 << " GeV" << std::endl;
    std::cout << "  decayProd.  : ( ";
    for (const auto& p : tau_info.getAllDecayProducts()) {
        std::cout << p->pdgId() << " ";
    }
    std::cout << ")" << std::endl;
}

void printTruthTauVtx(const xAOD::TruthVertex* tau_decay_vtx) {
    std::cout << "---------------------------------------" << std::endl;
    std::cout << "  IncomingParticles: " << tau_decay_vtx->nIncomingParticles() << std::endl;
    std::cout << "(";
    for (int i = 0; i < tau_decay_vtx->nIncomingParticles(); i++) {
        auto p = tau_decay_vtx->incomingParticle(i);
        std::cout << p->pdgId() << " ";
    }
    std::cout << ")" << std::endl;
    std::cout << "  OutgoingParticles: " << tau_decay_vtx->nOutgoingParticles() << std::endl;
    std::cout << "(";
    for (int i = 0; i < tau_decay_vtx->nOutgoingParticles(); i++) {
        auto p = tau_decay_vtx->outgoingParticle(i);
        std::cout << p->pdgId() << " ";
    }
    std::cout << ")" << std::endl;
    std::cout << "---------------------------------------" << std::endl;
}

TruthTauInfo getDAODTruthTauInfo(const xAOD::TruthVertex* tau_decay_vtx){
    TruthTauInfo ret;
    // printTruthTauVtx(tau_decay_vtx);
    if (tau_decay_vtx->incomingParticle(0)->absPdgId() != 15) {
        ret.isTransientDecay = true; 
        return ret; // return empty info if the incoming particle is not a tau
    }
    bool found_tau_nutrino = false;
    for (int i = 0; i < tau_decay_vtx->nOutgoingParticles(); i++) {
        auto p = tau_decay_vtx->outgoingParticle(i);
        if (p->absPdgId() == 16) { // check for tau neutrino
            found_tau_nutrino = true;
        }
    }
    if (!found_tau_nutrino) {
        ret.isTransientDecay = true; 
        return ret; // return empty info if no tau neutrino is found
    }
    ret.tau = tau_decay_vtx->incomingParticle(0);
    // printTruthTauVtx(tau_decay_vtx);
    for (int i = 0; i < tau_decay_vtx->nOutgoingParticles(); i++){
        auto p = tau_decay_vtx->outgoingParticle(i);
        if (p->isHadron()){
            ret.hadrons.push_back(p);
            if (p->isCharged()) {ret.hadrons_charged.push_back(p);}
            else                {ret.hadrons_neutral.push_back(p);}
        }
        if (p->isChLepton()) {ret.leptons.push_back(p);}
        if (p->isNeutrino()) {
            ret.neutrinos.push_back(p);
            if (p->absPdgId() == 12) {ret.isElectronic = true;}
            if (p->absPdgId() == 14) {ret.isMuonic = true;}
        }
    }
    if (!ret.isElectronic && !ret.isMuonic){
        ret.isHadronic = true;
    }
    ret.p4TruthVis = TLorentzVector(0, 0, 0, 0);
    for (auto atp : ret.hadrons) { ret.p4TruthVis += atp->p4(); }
    for (auto atp : ret.leptons) { ret.p4TruthVis += atp->p4(); }
    ret.p4TruthInVis = TLorentzVector(0, 0, 0, 0);
    for (auto atp : ret.neutrinos) { ret.p4TruthInVis += atp->p4(); }
    return ret;
}

std::vector<TruthTauPair> findDAODTruthHttHadPair(const xAOD::TruthVertexContainer& TruthTausWithDecayVertices) {
    std::vector<TruthTauPair> tau_pairs;
    std::vector<TruthTauInfo> tauhad_infos;
    for (auto tau_decay_vtx : TruthTausWithDecayVertices) {
        auto tmp_info = getDAODTruthTauInfo(tau_decay_vtx);
        if (tmp_info.isTransientDecay) continue;
        if (tmp_info.tau->p4().Pt() < 5e3) continue; // filter out generator cutted taus
        if (tmp_info.isHadronic) {
            tauhad_infos.push_back(tmp_info);
        }
    }
    if (tauhad_infos.size() < 2) {
        return tau_pairs; // return empty if less than 2 hadronic taus found
    }
    // find all htt had-had pairs
    for (size_t i = 0; i < tauhad_infos.size(); i++) {
        for (size_t j = i + 1; j < tauhad_infos.size(); j++) {
            if (tauhad_infos[i].tau->pdgId() * tauhad_infos[j].tau->pdgId() != -225) {
                // std::cout << "Killed: same sign taus: " << tauhad_infos[i].tau->pdgId() << " , " << tauhad_infos[j].tau->pdgId() << std::endl;
                continue; // require opposite sign taus
            }
            double m_tt = (tauhad_infos[i].p4TruthFull() + tauhad_infos[j].p4TruthFull()).M();
            if (m_tt > 130e3 || m_tt < 120e3) {
                // std::cout << "Killed: m_tt: " << m_tt / 1e3 << " GeV" << std::endl;
                continue; // require m_tt around 125 GeV
            }
            TruthTauInfo* lead_tau = nullptr;
            TruthTauInfo* subl_tau = nullptr;
            if (tauhad_infos[i].p4TruthVis.Pt() >= tauhad_infos[j].p4TruthVis.Pt()) {
                lead_tau = &tauhad_infos[i];
                subl_tau = &tauhad_infos[j];
            } else {
                lead_tau = &tauhad_infos[j];
                subl_tau = &tauhad_infos[i];
            }
            TruthTauPair tau_pair;
            tau_pair.tau_h0_info = *lead_tau;
            tau_pair.tau_h1_info = *subl_tau;
            tau_pair.taus = std::make_pair(*lead_tau, *subl_tau);
            tau_pair.found_hadhad = true;
            tau_pairs.push_back(tau_pair);
        }
    }
    return tau_pairs;
}

const xAOD::DiTauJet* getMatchedDitau(const TruthTauPair& ttp, const xAOD::DiTauJetContainer& ditauCont) {
    for (const auto& ditau : ditauCont) {
        if (ditau->nSubjets() < 2) continue; // ensure we have exactly two subjets
        TLorentzVector lead_p4;
        lead_p4.SetPtEtaPhiE(
            ditau->subjetPt(0),
            ditau->subjetEta(0),
            ditau->subjetPhi(0),
            ditau->subjetE(0)
        );
        TLorentzVector subl_p4;
        subl_p4.SetPtEtaPhiE(
            ditau->subjetPt(1),
            ditau->subjetEta(1),
            ditau->subjetPhi(1),
            ditau->subjetE(1)
        );
        if (lead_p4.DeltaR(ttp.tau_h0_info.p4TruthVis) < 0.2 && subl_p4.DeltaR(ttp.tau_h1_info.p4TruthVis) < 0.2) {
            return ditau;
        }
    }
    return nullptr; // return nullptr if no match found
}

TLorentzVector getLeadP4(const xAOD::DiTauJet* ditau){
    TLorentzVector lead_p4;
    lead_p4.SetPtEtaPhiE(
        ditau->subjetPt(0),
        ditau->subjetEta(0),
        ditau->subjetPhi(0),
        ditau->subjetE(0)
    );
    return lead_p4;
}

TLorentzVector getSublP4(const xAOD::DiTauJet* ditau){
    TLorentzVector subl_p4;
    subl_p4.SetPtEtaPhiE(
        ditau->subjetPt(1),
        ditau->subjetEta(1),
        ditau->subjetPhi(1),
        ditau->subjetE(1)
    );
    return subl_p4;
}

TLorentzVector getVecSumP4(const xAOD::DiTauJet* ditau){
    TLorentzVector lead_p4;
    lead_p4.SetPtEtaPhiE(
        ditau->subjetPt(0),
        ditau->subjetEta(0),
        ditau->subjetPhi(0),
        ditau->subjetE(0)
    );
    TLorentzVector subl_p4;
    subl_p4.SetPtEtaPhiE(
        ditau->subjetPt(1),
        ditau->subjetEta(1),
        ditau->subjetPhi(1),
        ditau->subjetE(1)
    );
    return (lead_p4 + subl_p4);
}

std::tuple<int, int, float, float> getSubjetsNTracksAndCharges(const xAOD::DiTauJet* ditau) {
    int charge = 0;
    int lead_ntracks = 0;
    int subl_ntracks = 0;
    int lead_charge = 0;
    int subl_charge = 0;

    for (const auto& xTrack : ditau->trackLinks()) {
        if (!xTrack.isValid()) {
            std::cout << "Invalid track link" << std::endl;
            continue;
        }
        for (int i = 0; i < ditau->nSubjets(); ++i) {  // loop over two leading subjets
            TLorentzVector tlvSubjet = TLorentzVector();
            tlvSubjet.SetPtEtaPhiE(ditau->subjetPt(i), ditau->subjetEta(i),
                                    ditau->subjetPhi(i), ditau->subjetE(i));
            double dR = tlvSubjet.DeltaR((*xTrack)->p4());

            if (dR < 0.1) {
                charge += (*xTrack)->charge();
                if (i == 0) {
                    lead_charge += (*xTrack)->charge();
                    lead_ntracks++;
                } else if (i == 1) {
                    subl_charge += (*xTrack)->charge();
                    subl_ntracks++;
                }
                break;  // prevents double counting of tracks
            }
        }  // loop over subjets
    }
    return std::make_tuple(lead_ntracks, subl_ntracks, lead_charge, subl_charge);
}

size_t getDiTauNTracks(const xAOD::DiTauJet* ditau){
    size_t ntracks = 0;
    for (const auto& xTrack : ditau->trackLinks()) {
        if (xTrack.isValid()) {
            ntracks++;
        }
    }
    return ntracks;
}

int getTauTruthNP(const TruthTauInfo& tau_info){
    return tau_info.hadrons_charged.size();
}

int getNPV(const xAOD::VertexContainer& vertices) {
    int npv = 0;
    for (const auto& vertex : vertices) {
        if (vertex->vertexType() == xAOD::VxType::PriVtx) {
            npv++;
        }
    }
    return npv;
}