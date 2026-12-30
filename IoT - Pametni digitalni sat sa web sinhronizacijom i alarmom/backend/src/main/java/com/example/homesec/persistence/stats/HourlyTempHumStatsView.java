package com.example.homesec.persistence.stats;

import jakarta.persistence.Column;
import jakarta.persistence.Entity;
import jakarta.persistence.Id;
import jakarta.persistence.Table;
import lombok.Getter;
import org.hibernate.annotations.Immutable;

import java.time.Instant;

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

    @Column(name = "avg_hum")
    private Double avgHum;

    @Column(name = "max_hum")
    private Double maxHum;

    @Column(name = "min_hum")
    private Double minHum;

    @Column(name = "avg_mq7")
    private Double avgMq7;

    @Column(name = "max_mq7")
    private Double maxMq7;

    @Column(name = "min_mq7")
    private Double minMq7;

    @Column(name = "avg_light")
    private Double avgLight;

    @Column(name = "max_light")
    private Double maxLight;

    @Column(name = "min_light")
    private Double minLight;
}
