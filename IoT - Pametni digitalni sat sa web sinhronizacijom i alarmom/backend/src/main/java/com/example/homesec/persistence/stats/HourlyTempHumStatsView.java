package com.example.homesec.persistence.stats;

import jakarta.persistence.Column;
import jakarta.persistence.Entity;
import jakarta.persistence.Id;
import jakarta.persistence.Table;
import lombok.Getter;
import org.hibernate.annotations.Immutable;

import java.time.Instant;
import java.time.ZonedDateTime;

@Entity
@Table(name = "hourly_temp_hum_stats")
@Immutable
@Getter
public class HourlyTempHumStatsView {

    @Id
    private Instant bucket;

    private String licence;

    @Column(name = "avg_temp")
    private Double avgTemp;

    @Column(name = "max_temp")
    private Double maxTemp;

    @Column(name = "min_temp")
    private Double minTemp;

}
