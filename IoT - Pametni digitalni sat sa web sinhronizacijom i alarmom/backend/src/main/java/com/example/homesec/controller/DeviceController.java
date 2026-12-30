package com.example.homesec.controller;

import com.example.homesec.exception.HomesecException;
import com.example.homesec.controller.model.SensorTelemetryDTO;
import com.example.homesec.persistence.SensorTelemetry;
import com.example.homesec.service.SensorTelemetryService;
import jakarta.annotation.Resource;
import lombok.extern.slf4j.Slf4j;
import org.antlr.v4.runtime.misc.NotNull;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.*;

import java.util.List;

@RestController
@RequestMapping("/device")
@CrossOrigin(origins = "*") // dozvoljava pozive sa frontenda (lokalno)
@Slf4j
public class DeviceController {

    @Resource
    private SensorTelemetryService sensorTelemetryService;

    @PostMapping("/sensor-telemetry")
    public ResponseEntity<String> createSensorTelemetry(@NotNull @RequestBody SensorTelemetryDTO sensorTelemetryDTO) {
        log.info("POST New sensor telemetry for device with licence: " + sensorTelemetryDTO.getLicence());
        try {
            sensorTelemetryService.save(sensorTelemetryDTO);
            return ResponseEntity.ok("DONE");
        } catch (RuntimeException e) {
            log.warn("POST New sensor telemetry failed: {}", e.getMessage());
            //NIKADA ne treba vracati poruku exceptiona na ovaj nacin jer ona moze otkriti
            //npr. kolone u bazi i sl. Ostavicemo ovako samo dok je aplikacija u fazi razvoja.
            return ResponseEntity.badRequest().body(e.getMessage());
        }
    }

    @GetMapping("/latest")
    public ResponseEntity<SensorTelemetry> getLatestTelemetry() {
        return sensorTelemetryService.getLatest()
                .map(ResponseEntity::ok)
                .orElse(ResponseEntity.notFound().build());
    }

}