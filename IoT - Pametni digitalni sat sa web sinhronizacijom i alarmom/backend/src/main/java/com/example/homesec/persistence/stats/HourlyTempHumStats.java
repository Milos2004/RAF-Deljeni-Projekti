package com.example.homesec.persistence.stats;

import lombok.AllArgsConstructor;
import lombok.Getter;
import lombok.NoArgsConstructor;
import lombok.Setter;

import java.time.Instant;

@AllArgsConstructor
@NoArgsConstructor
@Getter
@Setter
public class HourlyTempHumStats {

    private String licence;
    private Instant bucket;
    private Double avgTemp;
    private Double maxTemp;
    private Double minTemp;
    private Double avgHum;
    private Double maxHum;
    private Double minHum;
    private Double avgMq7;
    private Double maxMq7;
    private Double minMq7;
    private Double avgLight;
    private Double maxLight;
    private Double minLight;
}
