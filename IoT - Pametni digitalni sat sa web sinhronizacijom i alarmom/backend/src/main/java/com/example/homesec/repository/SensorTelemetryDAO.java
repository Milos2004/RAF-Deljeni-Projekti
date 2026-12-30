package com.example.homesec.repository;

import com.example.homesec.persistence.SensorTelemetry;
import com.example.homesec.persistence.stats.HourlyTempHumStats;
import com.example.homesec.persistence.stats.TempHumBucket;
import com.example.homesec.persistence.stats.TempHumGapfill;
import org.springframework.data.jpa.repository.JpaRepository;
import org.springframework.data.jpa.repository.Query;
import org.springframework.data.repository.query.Param;
import org.springframework.stereotype.Repository;

import java.time.Instant;
import java.util.List;
import java.util.Optional;

@Repository
public interface SensorTelemetryDAO extends JpaRepository<SensorTelemetry, Long> {

    @Query(value = """
            SELECT 
                licence AS licence,
                time_bucket('5 minutes', created) AS bucket,
                ROUND(AVG(temperature)::numeric, 2)::float AS avgTemp,
                ROUND(AVG(humidity)::numeric, 2)::float AS avgHumidity,
                ROUND(AVG(mq7_val)::numeric, 2)::float AS avgMq7,
                ROUND(AVG(light_val)::numeric, 2)::float AS avgLight,
                COUNT(*)::bigint AS totalReadings
            FROM sensor_telemetry
            WHERE created >= NOW() - INTERVAL '24 hours'
            GROUP BY licence, bucket
            ORDER BY bucket DESC, licence
            """, nativeQuery = true)
    List<TempHumBucket> find5MinBucketsLast24Hours();

    @Query(value = """
        SELECT 
            time_bucket_gapfill('10 minutes', created) AS bucket,
            licence AS licence,
            locf(AVG(temperature))::float AS filledTemp
        FROM sensor_telemetry
        WHERE created >= :start AND created <= :end
        GROUP BY bucket, licence
        ORDER BY bucket
        """, nativeQuery = true)
    List<TempHumGapfill> findGapfilledReadings(@Param("start") Instant start,
                                               @Param("end") Instant end);

    @Query("""
        SELECT new com.example.homesec.persistence.stats.HourlyTempHumStats(
            v.licence,
            v.bucket,
            v.avgTemp,
            v.maxTemp,
            v.minTemp,
            v.avgHum,
            v.maxHum,
            v.minHum,
            v.avgMq7,
            v.maxMq7,
            v.minMq7,
            v.avgLight,
            v.maxLight,
            v.minLight
        )
        FROM HourlyTempHumStatsView v
        WHERE v.licence = :licence
          AND v.bucket >= :start
        ORDER BY v.bucket DESC
        """)
    List<HourlyTempHumStats> findHourlyStatsForLicence(
            @Param("licence") String licence,
            @Param("start") Instant start
    );

    Optional<SensorTelemetry> findTopByOrderByCreatedDesc();

}