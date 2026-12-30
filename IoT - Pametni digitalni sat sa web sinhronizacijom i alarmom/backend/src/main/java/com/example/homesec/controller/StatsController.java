package com.example.homesec.controller;

import com.example.homesec.exception.HomesecException;
import com.example.homesec.persistence.stats.HourlyTempHumStats;
import com.example.homesec.persistence.stats.TempHumBucket;
import com.example.homesec.persistence.stats.TempHumGapfill;
import com.example.homesec.service.SensorTelemetryService;
import jakarta.annotation.Resource;
import lombok.extern.slf4j.Slf4j;
import org.springframework.format.annotation.DateTimeFormat;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.*;

import java.time.Instant;
import java.time.ZonedDateTime;
import java.util.List;

@RestController
@RequestMapping("/stats")
@Slf4j
public class StatsController {

    @Resource
    private SensorTelemetryService sensorTelemetryService;

    @GetMapping("/daily-trend")
    public ResponseEntity<?> getDailyTrend() {
        log.info("GET Daily temperature and humidity trend (5-minute buckets for last 24h)");
        try {
            List<TempHumBucket> trend = sensorTelemetryService.get5MinBucketsLast24Hours();
            return ResponseEntity.ok(trend);
        } catch (RuntimeException e) {
            log.warn("GET Daily trend failed: {}", e.getMessage());
            //NIKADA ne treba vracati poruku exceptiona na ovaj nacin jer ona moze otkriti
            //npr. kolone u bazi i sl. Ostavicemo ovako samo dok je aplikacija u fazi razvoja.
            return ResponseEntity.badRequest().body(e.getMessage());
        }
    }

    @GetMapping("/{licence}/hourly-stats")
    public ResponseEntity<?> getHourlyStatsForDevice(
            @PathVariable String licence,
            @RequestParam(defaultValue = "1") int days
    ) {
        log.info("GET Hourly stats for device licence: {} for last {} days", licence, days);
        try {
            List<HourlyTempHumStats> hourlyStats = sensorTelemetryService.getHourlyStatsForLicence(licence, days);
            return ResponseEntity.ok(hourlyStats);
        } catch (RuntimeException e) {
            log.warn("GET Hourly stats failed: {}", e.getMessage());
            return ResponseEntity.badRequest().body(e.getMessage());
        }
    }

    @GetMapping("/continuous-readings")
    public ResponseEntity<?> getContinuousReadings(
            @RequestParam @DateTimeFormat(iso = DateTimeFormat.ISO.DATE_TIME) Instant start,
            @RequestParam @DateTimeFormat(iso = DateTimeFormat.ISO.DATE_TIME) Instant end
    ) {
        log.info("GET Continuous (gapfilled) readings from {} to {}", start, end);
        try {
            List<TempHumGapfill> continuousData = sensorTelemetryService.getGapfilledReadings(start, end);
            return ResponseEntity.ok(continuousData);
        } catch (RuntimeException e) {
            log.warn("GET Continuous (gapfilled) readings failed: {}", e.getMessage());
            return ResponseEntity.badRequest().body(e.getMessage());
        }
    }
}
