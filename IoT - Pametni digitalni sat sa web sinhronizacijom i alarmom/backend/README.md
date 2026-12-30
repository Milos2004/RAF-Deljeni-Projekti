# homesec-backend

## Prerequisites

Before building the project, make sure you have the following installed:

- **Java 17**
- **maven**
- **Docker**

## PostgreSQL/Timescale
Make sure PostgreSQL/Timescale server is running: \
1. Check if the container is running: `docker ps`
2. If the container isn't running, check if it exists: `docker ps -a`
3. If the container exists, start it: `docker start container_id`
4. If the container doesn't exist run:
   `docker compose up -d`
   (make sure you run this command from the directory where docker-compose.yml is stored)

## Build
`mvn clean package` \
`java -jar target/homesec.jar`

Note that you don't have to create tables manually before running the application. \
In the application.properties file, the configuration: \
`spring.jpa.hibernate.ddl-auto=create` \
ensures that the tables are created automatically. \
After having some data inserted, change the value to **update**, so only the changes you made 
in domain classes are applied. \
Use **validate** if you want Hibernate to only verify that the database schema matches your 
domain classes without making any modifications. \
If there is a mismatch, the application will
fail to start, preventing runtime errors. \
If you don't want any of this to happen, set the value to **none**.

**Important**: Options like create and update should never be used in production environments, \
as they can cause accidental data loss or unexpected schema changes. \
For production, use validate or none.

If you used `spring.jpa.hibernate.ddl-auto=create` to create the tables, make sure to run \
the following command directly in the database: \
`ALTER TABLE sensor_telemetry DROP CONSTRAINT sensor_telemetry_pkey;`

If you changed `spring.jpa.hibernate.ddl-auto` to a value other than created, \
you can run the DDL script directly in the database (the script is located in resources/static/data-ddl.sql).

### Creating a hypertable
In order to use Timescale features, run the following command directly in the database: \
`SELECT create_hypertable('sensor_telemetry', 'created');`

### Creating a materialized view

`CREATE MATERIALIZED VIEW hourly_temp_hum_stats` \
`WITH (timescaledb.continuous) AS` \
`SELECT` \
`licence,` \
`time_bucket('1 hour', created) AS bucket,` \
`AVG(temperature) AS avg_temp,` \
`MAX(temperature) AS max_temp,` \
`MIN(temperature) AS min_temp` \
`FROM sensor_telemetry` \
`GROUP BY licence, bucket;` 

### Data compression query - just an example, you don't have to run it

`ALTER TABLE sensor_telemetry SET (` \
`timescaledb.compress,` \
`timescaledb.compress_segmentby = 'licence'` \
`);`

`SELECT add_compression_policy('sensor_telemetry', INTERVAL '7 days');`