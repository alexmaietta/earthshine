#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace earthshine {

class ParseError : public std::runtime_error {
  public:
    explicit ParseError(const std::string& message);
    ParseError(std::size_t line, const std::string& message);

    std::optional<std::size_t> Line() const;

  private:
    std::optional<std::size_t> m_line;
};

struct LandFractionGrid {
    std::vector<double> subLatitudeDeg;
    std::vector<double> cmlWestDeg;
    std::vector<double> values;
};

class Dataset {
  public:
    static const Dataset& Spring2008();
    static Dataset Load(const std::filesystem::path& path);
    static Dataset Parse(std::string_view text);

    std::size_t size() const;

    const std::vector<double>& WavelengthUm() const;
    const std::vector<double>& ChannelWidthUm() const;

    const std::vector<double>& ZeroPhaseRadiance() const;
    const std::vector<double>& ZeroPhaseRadianceUncertainty() const;
    const std::vector<double>& Broadening() const;
    const std::vector<double>& BroadeningUncertainty() const;
    const std::vector<double>& Asymmetry() const;
    const std::vector<double>& AsymmetryUncertainty() const;
    const std::vector<double>& DiurnalMeanRelativeUncertainty() const;
    const std::vector<double>& Modulation() const;
    const std::vector<double>& ModulationUncertainty() const;
    const std::vector<double>& RelativeUncertainty() const;

    const LandFractionGrid& LandFractions() const;

  private:
    Dataset(std::vector<std::vector<double>> columns, LandFractionGrid landFractions);

    std::vector<double> m_wavelengthUm;
    std::vector<double> m_channelWidthUm;
    std::vector<double> m_zeroPhaseRadiance;
    std::vector<double> m_zeroPhaseRadianceUncertainty;
    std::vector<double> m_broadening;
    std::vector<double> m_broadeningUncertainty;
    std::vector<double> m_asymmetry;
    std::vector<double> m_asymmetryUncertainty;
    std::vector<double> m_diurnalMeanRelativeUncertainty;
    std::vector<double> m_modulation;
    std::vector<double> m_modulationUncertainty;
    std::vector<double> m_relativeUncertainty;
    LandFractionGrid m_landFractions;
};

} // namespace earthshine
