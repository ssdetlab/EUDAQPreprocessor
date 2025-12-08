#include "TCanvas.h"
#include "TH1.h"
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <vector>

#include "Analysis/AnalysisFuncitons.hpp"
#include "DetectorEvent.h"
#include "TChain.h"
#include "TFile.h"
#include "TTree.h"
#include "Types/DetectorEvent.hpp"
#include "detail/PairHash.hpp"

int main() {
  std::vector<std::string> inPaths = {
      "/home/romanurmanov/work/Apollon/eudaq_data/raw/Apollon_cosmic_runs/"
      "data_Run167_Nov18_19/ev_data",
      "/home/romanurmanov/work/Apollon/eudaq_data/raw/Apollon_cosmic_runs/"
      "data_Run169_Nov19_21/ev_data",
      "/home/romanurmanov/work/Apollon/eudaq_data/raw/Apollon_cosmic_runs/"
      "data_Run172_Nov21_24/ev_data",
      "/home/romanurmanov/work/Apollon/eudaq_data/raw/Apollon_cosmic_runs/"
      "data_Run173_Nov24_25/ev_data",
      "/home/romanurmanov/work/Apollon/eudaq_data/raw/Apollon_cosmic_runs/"
      "data_Run175_Nov25_26/ev_data"};
  std::string treeName = "MyTree";

  TChain *inChain = new TChain(treeName.c_str(), treeName.c_str());
  for (const auto &inPath : inPaths) {
    for (const auto &entry : std::filesystem::directory_iterator(inPath)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".root") {
        continue;
      }
      inChain->Add(entry.path().c_str());
    }
  }

  // TFile *inFile = new TFile(inPaths.at(0).c_str());
  // TTree *inChain = (TTree *)inFile->Get(treeName.c_str());

  std::string outPath = "/home/romanurmanov/work/Apollon/eudaq_data/processed/"
                        "tree_Run175.root";
  TFile *outFile = new TFile(outPath.c_str(), "RECREATE");
  TTree *outTree = new TTree("MyTree", "MyTree");

  std::size_t skip = 0;

  double norm = inChain->GetEntries() - skip;

  detector_event *detEvent = nullptr;
  inChain->SetBranchAddress("event", &detEvent);

  ApollonIo::DetectorEvent outDetEvent;
  ULong64_t eventId = 0;
  outTree->Branch("event", &outDetEvent);
  outTree->Branch("eventId", &eventId);

  TH1I *rawOcc = new TH1I("rawOcc", "rawOcc", 1024 * 512, 0, 1024 * 512);
  TH1I *filteredOcc =
      new TH1I("filteredOcc", "filteredOcc", 1024 * 512, 0, 1024 * 512);

  std::unordered_map<int, double> norms;
  std::unordered_map<int, double> meanHitCounts;
  std::unordered_map<int, double> mean2HitCounts;
  std::unordered_map<int, std::unordered_map<Hit, double, PairHash>>
      totHitCounts;
  for (std::size_t i = skip; i < inChain->GetEntries(); i++) {
    inChain->GetEntry(i);
    for (const auto &staveEv : detEvent->st_ev_buffer) {
      int staveId = 0;
      if (detEvent->run_number <= 169) {
        staveId = staveEv.stave_id;
      } else {
        staveId = (staveEv.stave_id == 0) ? 1 : 0;
      }

      for (const auto &chipEv : staveEv.ch_ev_buffer) {
        int id = 100 * detEvent->run_number + 10 * staveId + chipEv.chip_id;
        norms[id]++;
        meanHitCounts[id] += chipEv.hits.size();
        mean2HitCounts[id] += chipEv.hits.size() * chipEv.hits.size();
        for (const auto &[hitX, hitY] : chipEv.hits) {
          totHitCounts[id][{hitX, hitY}]++;
          rawOcc->Fill(512 * hitX + hitY);
        }
      }
    }
  }
  std::unordered_map<int, std::unordered_set<Hit, PairHash>> noisyPixels;
  for (const auto &[id, hitCounts] : totHitCounts) {
    double mean = meanHitCounts[id] / norms[id];
    double mean2 = mean2HitCounts[id] / norms[id];
    double std = mean2 - mean * mean;

    for (const auto &[hit, count] : hitCounts) {
      if (count > 1e4) {
        noisyPixels[id].insert(hit);
      }
      if ((count - mean) / std > 3) {
        noisyPixels[id].insert(hit);
      }
    }
  }

  int totErr = 0;
  int totEntries = 0;
  for (std::size_t i = skip; i < inChain->GetEntries(); i++) {
    inChain->GetEntry(i);

    if (detEvent->st_ev_buffer.size() < 2) {
      continue;
    }
    totEntries++;
    outDetEvent.trg_n = detEvent->trg_n;
    outDetEvent.ts_begin = detEvent->ts_begin;
    outDetEvent.ts_end = detEvent->ts_end;
    outDetEvent.run_number = detEvent->run_number;

    std::vector<ApollonIo::StaveEvent> outStaveEvents;
    outStaveEvents.reserve(detEvent->st_ev_buffer.size());
    // int requiredStaveId = 0;
    // int requiredStaveSize = 1;
    // int requiredChipSize = 4;

    if (detEvent->st_ev_buffer.at(0).trg_n !=
        detEvent->st_ev_buffer.at(1).trg_n) {
      totErr++;
      // std::cout << "ERROR: " << detEvent->st_ev_buffer.at(0).trg_n << " -- "
      //           << detEvent->st_ev_buffer.at(1).trg_n << ": "
      //           << detEvent->run_number << ", " << detEvent->trg_n << ", "
      //           << std::abs((double)detEvent->st_ev_buffer.at(0).ts_begin -
      //                       (double)detEvent->st_ev_buffer.at(1).ts_begin) /
      //                  1e6
      //           << ", "
      //           << std::abs((double)detEvent->st_ev_buffer.at(0).ts_end -
      //                       (double)detEvent->st_ev_buffer.at(0).ts_begin) /
      //                  1e6
      //           << ", "
      //           << std::abs((double)detEvent->st_ev_buffer.at(1).ts_end -
      //                       (double)detEvent->st_ev_buffer.at(1).ts_begin) /
      //                  1e6
      //           << "\n";
      continue;
    } else {
      std::cout << "PASSED: " << detEvent->st_ev_buffer.at(0).trg_n << " -- "
                << detEvent->st_ev_buffer.at(1).trg_n << ": "
                << detEvent->run_number << ", " << detEvent->trg_n << ", "
                << std::abs((double)detEvent->st_ev_buffer.at(0).ts_begin -
                            (double)detEvent->st_ev_buffer.at(1).ts_begin) /
                       1e6
                << ", "
                << std::abs((double)detEvent->st_ev_buffer.at(0).ts_end -
                            (double)detEvent->st_ev_buffer.at(0).ts_begin) /
                       1e6
                << ", "
                << std::abs((double)detEvent->st_ev_buffer.at(1).ts_end -
                            (double)detEvent->st_ev_buffer.at(1).ts_begin) /
                       1e6
                << "\n";
    }
    for (const auto &staveEv : detEvent->st_ev_buffer) {
      int staveId = 0;
      if (detEvent->run_number <= 169) {
        staveId = staveEv.stave_id;
      } else {
        staveId = (staveEv.stave_id == 0) ? 1 : 0;
      }

      // if (staveId != requiredStaveId) {
      //   continue;
      // }
      // if (staveEv.ch_ev_buffer.size() != requiredChipSize) {
      //   continue;
      // }
      ApollonIo::StaveEvent outStaveEvent;

      outStaveEvent.stave_id = staveId;
      std::vector<ApollonIo::ChipEvent> outChipEvents;
      outChipEvents.reserve(staveEv.ch_ev_buffer.size());
      for (const auto &chipEv : staveEv.ch_ev_buffer) {
        int id = 100 * detEvent->run_number + 10 * staveId + chipEv.chip_id;
        ApollonIo::ChipEvent outChipEvent;

        // ALPIDE readout flags
        outChipEvent.is_busy_violation = chipEv.is_busy_violation;
        outChipEvent.is_flushed_incomplete = chipEv.is_flushed_incomplete;
        outChipEvent.is_strobe_extended = chipEv.is_strobe_extended;
        outChipEvent.is_busy_transition = chipEv.is_busy_transition;

        // MOSAIC readout flags
        outChipEvent.end_of_run = chipEv.end_of_run;
        outChipEvent.overflow = chipEv.overflow;
        outChipEvent.timeout = chipEv.timeout;
        outChipEvent.header_error = chipEv.header_error;
        outChipEvent.decoder_10b8b_error = chipEv.decoder_10b8b_error;
        outChipEvent.event_oversize_error = chipEv.event_oversize_error;

        outChipEvent.chip_id = chipEv.chip_id;
        outChipEvent.channel = chipEv.channel;

        std::unordered_set<Hit, PairHash> hits;
        for (const auto &hit : chipEv.hits) {
          if (noisyPixels[id].contains(hit)) {
            continue;
          }
          hits.insert(hit);
          filteredOcc->Fill(512 * hit.first + hit.second);
        }
        if (hits.empty()) {
          continue;
        }

        outChipEvent.hits = getClusters(hits);
        outChipEvents.push_back(std::move(outChipEvent));
      }
      // if (outChipEvents.size() != requiredChipSize) {
      //   continue;
      // }
      if (staveId == 0 && outChipEvents.size() != 4) {
        continue;
      } else if (staveId == 1 && outChipEvents.size() != 5) {
        continue;
      }
      outStaveEvent.ch_ev_buffer = outChipEvents;
      outStaveEvents.push_back(std::move(outStaveEvent));
    }
    if (outStaveEvents.size() < 2) {
      continue;
    }
    outDetEvent.st_ev_buffer = outStaveEvents;
    outTree->Fill();

    eventId++;
    if (i % 100 == 0) {
      std::cout << i << "/" << inChain->GetEntries() << "\n";
    }
  }

  std::cout << "\n\n\nTOT ERR " << totErr << "/" << totEntries << "\n\n\n";

  TCanvas *c1 = new TCanvas("c1", "c1", 800, 800);
  rawOcc->Draw("hist");
  c1->SaveAs("raw.pdf");

  TCanvas *c2 = new TCanvas("c2", "c2", 800, 800);
  filteredOcc->Draw("hist");
  c2->SaveAs("filtered.pdf");

  outTree->Write();
  outFile->Close();

  return 0;
}
