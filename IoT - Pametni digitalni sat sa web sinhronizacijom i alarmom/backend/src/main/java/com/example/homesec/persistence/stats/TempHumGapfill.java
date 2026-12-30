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
public class TempHumGapfill {

    private Instant bucket;
    private String licence;
    private Double filledTemp;
}
