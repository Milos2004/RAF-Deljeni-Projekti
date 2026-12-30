package com.example.homesec.service;

import com.example.homesec.controller.model.SensorTelemetryDTO;
import com.example.homesec.exception.HomesecException;
import com.example.homesec.persistence.SensorTelemetry;
import com.example.homesec.persistence.SensorType;
import com.example.homesec.persistence.stats.HourlyTempHumStats;
import com.example.homesec.persistence.stats.TempHumBucket;
import com.example.homesec.persistence.stats.TempHumGapfill;
import com.example.homesec.repository.SensorTelemetryDAO;
import jakarta.annotation.Resource;
import lombok.AllArgsConstructor;
import org.springframework.stereotype.Service;

import java.time.Instant;
import java.time.ZonedDateTime;
import java.time.temporal.ChronoUnit;
import java.util.List;
import java.util.Optional;

@Service
@AllArgsConstructor
public class SensorTelemetryService {

    @Resource
    private SensorTelemetryDAO sensorTelemetryDAO;

    public SensorTelemetry save(SensorTelemetryDTO sensorTelemetryDTO) {
        SensorTelemetry sensorTelemetry = SensorTelemetry.builder()
                .licence(sensorTelemetryDTO.getLicence())
                .sensorType(SensorType.fromValue(sensorTelemetryDTO.getSensorType()))
                .humidity(sensorTelemetryDTO.getHumidity())
                .temperature(sensorTelemetryDTO.getTemperature())
                .dht_valid(sensorTelemetryDTO.getDht_valid())
                .light_val(sensorTelemetryDTO.getLight_val())
                .mq7_val(sensorTelemetryDTO.getMq7_val())
                .build();

        return sensorTelemetryDAO.save(sensorTelemetry);
    }

    public List<TempHumBucket> get5MinBucketsLast24Hours() throws HomesecException {
        return sensorTelemetryDAO.find5MinBucketsLast24Hours();
    }

    public List<HourlyTempHumStats> getHourlyStatsForLicence(String licence, int days) {
        if (licence == null || licence.isBlank()) {
            throw new IllegalArgumentException("Device licence must not be empty.");
        }
        if (days <= 0 || days > 365) {
            throw new IllegalArgumentException("Days parameter must be between 1 and 365.");
        }

        Instant start = Instant.now().minus(days, ChronoUnit.DAYS);
        return sensorTelemetryDAO.findHourlyStatsForLicence(licence, start);
    }

    public List<TempHumGapfill> getGapfilledReadings(Instant start, Instant end) {
        if (start == null || end == null) {
            throw new IllegalArgumentException("Start and end timestamps must not be null.");
        }
        if (start.isAfter(end)) {
            throw new IllegalArgumentException("Start timestamp must be before or equal to end timestamp.");
        }
        return sensorTelemetryDAO.findGapfilledReadings(start, end);
    }

    public List<SensorTelemetry> getAll() {
        return sensorTelemetryDAO.findAll();
    }

    public Optional<SensorTelemetry> getLatest() {
        return sensorTelemetryDAO.findTopByOrderByCreatedDesc();
    }

}
