package com.example.homesec.persistence.stats;

import lombok.AllArgsConstructor;
import lombok.Getter;
import lombok.NoArgsConstructor;
import lombok.Setter;

import java.time.Instant;
import java.time.ZonedDateTime;

@AllArgsConstructor
@NoArgsConstructor
@Getter
@Setter
public class TempHumBucket {

    private String licence;
    private Instant bucket;
    private Double avgTemp;
    private Double avgHumidity;
    private Double avgMq7;
    private Double avgLight;
    private Long totalReadings;

}
